/*************************************************************************
 * Copyright (c) 2011 AT&T Intellectual Property
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the Eclipse Public License v2.0
 * which accompanies this distribution, and is available at
 * https://www.eclipse.org/org/documents/epl-2.0/EPL-2.0.html
 *
 * Contributors: Details at https://graphviz.org
 *************************************************************************/

#include "config.h"

#include <assert.h>
#include <dotgen/dot.h>
#include <stdbool.h>
#include <stddef.h>
#include <util/alloc.h>
#include <util/gv_math.h>

/// update the clusters of `g` for a slot opened at position `pos` of rank `r`
static void shift_clusters(graph_t *g, int r, int pos) {
  for (int c = 1; c <= GD_n_cluster(g); c++) {
    graph_t *const clust = GD_clust(g)[c];
    if (r < GD_minrank(clust) || r > GD_maxrank(clust))
      continue;
    rank_t *const rk = &GD_rank(clust)[r];
    if (rk->n > 0) {
      // the root’s rank may have been reallocated, so find our start through
      // the leader, whose order has already been updated
      const int first = ND_order(GD_rankleader(clust)[r]);
      rk->v = GD_rank(dot_root(g))[r].v + first;
      if (first < pos && pos < first + rk->n)
        rk->n++;
    }
    shift_clusters(clust, r, pos);
  }
}

static node_t *make_vn_slot(graph_t *g, int r, int pos) {
  int i;
  node_t *n;

  assert(GD_rank(g)[r].av == GD_rank(g)[r].v);
  GD_rank(g)[r].av = gv_recalloc(GD_rank(g)[r].av, GD_rank(g)[r].an,
                                 GD_rank(g)[r].an + 1, sizeof(node_t *));
  ++GD_rank(g)[r].an;
  GD_rank(g)[r].v = GD_rank(g)[r].av;
  node_t **const v = GD_rank(g)[r].v;
  for (i = GD_rank(g)[r].n; i > pos; i--) {
    v[i] = v[i - 1];
    ND_order(v[i])++;
  }
  n = v[pos] = virtual_node(g);
  ND_order(n) = pos;
  ND_rank(n) = r;
  v[++GD_rank(g)[r].n] = NULL;
  shift_clusters(g, r, pos);
  return v[pos];
}

#define HLB 0 /* hard left bound */
#define HRB 1 /* hard right bound */
#define SLB 2 /* soft left bound */
#define SRB 3 /* soft right bound */

static void findlr(node_t *u, node_t *v, int *lp, int *rp) {
  int l, r;
  l = ND_order(u);
  r = ND_order(v);
  if (l > r) {
    SWAP(&l, &r);
  }
  *lp = l;
  *rp = r;
}

/// get the orders of the left and right end points of a label’s edge
static void label_ends(node_t *label, int *left, int *right) {
  assert(ND_out(label).size == 2);
  findlr(aghead(ND_out(label).list[0]), aghead(ND_out(label).list[1]), left,
         right);
}

static void setbounds(node_t *v, int *bounds, int lpos, int rpos) {
  int i, l, r, ord;
  edge_t *f;

  if (ND_node_type(v) == VIRTUAL) {
    ord = ND_order(v);
    if (ND_in(v).size == 0) { /* flat */
      label_ends(v, &l, &r);
      /* the other flat edge could be to the left or right */
      if (r <= lpos)
        bounds[SLB] = bounds[HLB] = ord;
      else if (l >= rpos)
        bounds[SRB] = bounds[HRB] = ord;
      /* could be spanning this one */
      else if (l < lpos && r > rpos)
        ; // ignore
      /* must have intersecting ranges */
      else {
        if (l < lpos || (l == lpos && r < rpos))
          bounds[SLB] = ord;
        if (r > rpos || (r == rpos && l > lpos))
          bounds[SRB] = ord;
      }
    } else { /* forward */
      bool onleft, onright;
      onleft = onright = false;
      for (i = 0; (f = ND_out(v).list[i]); i++) {
        if (ND_order(aghead(f)) <= lpos) {
          onleft = true;
          continue;
        }
        if (ND_order(aghead(f)) >= rpos) {
          onright = true;
          continue;
        }
      }
      if (onleft && !onright)
        bounds[HLB] = ord + 1;
      if (onright && !onleft)
        bounds[HRB] = ord - 1;
    }
  }
}

/// a range `[first, end)` of positions in a rank
typedef struct {
  int first;
  int end;
} span_t;

static bool span_contains(span_t span, int pos) {
  return span.first <= pos && pos < span.end;
}

/// the positions a cluster occupies on a rank it has nodes on
///
/// Crossing minimization puts the nodes of a cluster next to each other within
/// a rank, and `shift_clusters` accounts for labels inserted since, so one span
/// per rank is enough. Positions on different ranks are not comparable, so each
/// rank has its own span.
static span_t cluster_span(graph_t *clust, int r) {
  const rank_t *const rk = &GD_rank(clust)[r];
  const int first = ND_order(rk->v[0]);
  return (span_t){.first = first, .end = first + rk->n};
}

/// does this cluster have nodes on both rank `r - 1` and rank `r`?
static bool on_both_ranks(graph_t *clust, int r) {
  return GD_minrank(clust) < r && r <= GD_maxrank(clust) &&
         GD_rank(clust)[r - 1].n > 0 && GD_rank(clust)[r].n > 0;
}

/// extend a cluster’s span on a rank by the labels that depend on it
///
/// A label left of a cluster whose left end point is in the cluster, or right
/// of it with its right end point in the cluster, has to stay within the
/// cluster’s bounding box. Labels with only their other end point in the
/// cluster can be in between.
///
/// @param rk Rank of the root graph containing the labels
/// @param label_span Span of the cluster on this rank
/// @param edge_span Span of the cluster on the rank below, which has the end
///   points of the labels’ edges
/// @return `label_span`, extended
static span_t with_labels(const rank_t *rk, span_t label_span,
                          span_t edge_span) {
  int left, right;
  for (int i = label_span.first - 1; i >= 0 && ND_alg(rk->v[i]) != NULL; i--) {
    label_ends(rk->v[i], &left, &right);
    if (span_contains(edge_span, left)) {
      label_span.first = i;
    } else if (!span_contains(edge_span, right)) {
      break;
    }
  }
  for (int i = label_span.end; i < rk->n && ND_alg(rk->v[i]) != NULL; i++) {
    label_ends(rk->v[i], &left, &right);
    if (span_contains(edge_span, right)) {
      label_span.end = i + 1;
    } else if (!span_contains(edge_span, left)) {
      break;
    }
  }
  return label_span;
}

/// narrow a range of label slots to those consistent with clusters
///
/// `make_LR_constraints` keeps a label between the end points of its edge, and
/// `contain_clustnodes` and `keepout_othernodes` keep every cluster in one
/// piece across ranks. If the label’s slot puts it on the other side of a
/// cluster than its end points are, these cannot both be met. Only clusters on
/// both ranks relate the label to the end points.
///
/// @param g Graph whose clusters to consider
/// @param edge_rank Rank of the edge; the label goes on the rank above
/// @param lpos Order of the edge’s left end point
/// @param rpos Order of the edge’s right end point
/// @param lo [in,out] First allowed slot
/// @param hi [in,out] Last allowed slot
static void cluster_limits(graph_t *g, int edge_rank, int lpos, int rpos,
                           int *lo, int *hi) {
  for (int c = 1; c <= GD_n_cluster(g); c++) {
    graph_t *const clust = GD_clust(g)[c];
    if (!on_both_ranks(clust, edge_rank))
      continue;
    const span_t edge_span = cluster_span(clust, edge_rank);
    const span_t extended =
        with_labels(&GD_rank(dot_root(g))[edge_rank - 1],
                    cluster_span(clust, edge_rank - 1), edge_span);

    if (edge_span.end <= lpos) { // cluster is left of the edge
      *lo = imax(*lo, extended.end);
    } else if (span_contains(edge_span, lpos)) {
      *lo = imax(*lo, extended.first);
    }
    if (edge_span.first > rpos) { // cluster is right of the edge
      *hi = imin(*hi, extended.first);
    } else if (span_contains(edge_span, rpos)) {
      *hi = imin(*hi, extended.end);
    }

    cluster_limits(clust, edge_rank, lpos, rpos, lo, hi);
  }
}

/// move a label slot out from between a cluster and the labels depending on it
///
/// `keepout_othernodes` keeps the nearest node unrelated to a cluster out of
/// its bounding box, and with it anything further away.
///
/// @param g Graph whose clusters to consider
/// @param edge_rank Rank of the edge; the label goes on the rank above
/// @param lpos Order of the edge’s left end point
/// @param rpos Order of the edge’s right end point
/// @param pos Proposed slot
/// @return Slot to use
static int skip_dependent_labels(graph_t *g, int edge_rank, int lpos, int rpos,
                                 int pos) {
  for (int c = 1; c <= GD_n_cluster(g); c++) {
    graph_t *const clust = GD_clust(g)[c];
    if (!on_both_ranks(clust, edge_rank))
      continue;
    // inner clusters first, as an outer one’s labels are a superset of theirs
    pos = skip_dependent_labels(clust, edge_rank, lpos, rpos, pos);

    const span_t edge_span = cluster_span(clust, edge_rank);
    if (span_contains(edge_span, lpos) || span_contains(edge_span, rpos))
      continue;
    const span_t label_span = cluster_span(clust, edge_rank - 1);
    const span_t extended = with_labels(&GD_rank(dot_root(g))[edge_rank - 1],
                                        label_span, edge_span);
    // Slot `i` is the gap before the node at position `i`. So the slot at
    // `label_span.first` is between the cluster and the labels left of it, but
    // the one at `extended.first` is already left of those labels.
    if (extended.first < pos && pos <= label_span.first) {
      pos = extended.first;
    } else if (label_span.end <= pos && pos < extended.end) {
      pos = extended.end;
    }
  }
  return pos;
}

/// narrow a range of label slots to those consistent with existing labels
///
/// Labels of edges that do not overlap have to be in the order of their edges.
/// Otherwise `checkLabelOrder` reorders them later, without regard to clusters.
///
/// @param g Root graph
/// @param edge_rank Rank of the edge; the label goes on the rank above
/// @param lpos Order of the edge’s left end point
/// @param rpos Order of the edge’s right end point
/// @param lo [in,out] First allowed slot
/// @param hi [in,out] Last allowed slot
static void label_limits(graph_t *g, int edge_rank, int lpos, int rpos, int *lo,
                         int *hi) {
  const rank_t *const rk = &GD_rank(g)[edge_rank - 1];
  for (int i = 0; i < rk->n; i++) {
    if (ND_alg(rk->v[i]) == NULL)
      continue;
    int left, right;
    label_ends(rk->v[i], &left, &right);
    if (right <= lpos) {
      *lo = imax(*lo, i + 1);
    } else if (left >= rpos) {
      *hi = imin(*hi, i);
    }
  }
}

/// choose where to put the label of a flat edge on the rank above the edge
///
/// This takes the middle of the slots allowed by the nodes on that rank, then
/// moves it as little as possible to suit clusters and existing labels.
///
/// @param g Root graph
/// @param e Edge to place the label of
/// @return Position to insert the label at, from 0 to the size of the rank
static int flat_limits(graph_t *g, edge_t *e) {
  int lnode, rnode, bounds[4], lpos, rpos, pos;

  const int edge_rank = ND_rank(agtail(e));
  const int label_rank = edge_rank - 1;
  node_t **const rank = GD_rank(g)[label_rank].v;
  lnode = 0;
  rnode = GD_rank(g)[label_rank].n - 1;
  bounds[HLB] = bounds[SLB] = lnode - 1;
  bounds[HRB] = bounds[SRB] = rnode + 1;
  findlr(agtail(e), aghead(e), &lpos, &rpos);
  while (lnode <= rnode) {
    setbounds(rank[lnode], bounds, lpos, rpos);
    if (lnode != rnode)
      setbounds(rank[rnode], bounds, lpos, rpos);
    lnode++;
    rnode--;
    if (bounds[HRB] - bounds[HLB] <= 1)
      break;
  }
  if (bounds[HLB] <= bounds[HRB])
    pos = (bounds[HLB] + bounds[HRB] + 1) / 2;
  else
    pos = (bounds[SLB] + bounds[SRB] + 1) / 2;

  // If limits conflict, no slot meets them all. Prefer clusters over labels,
  // and the position from above over clusters that conflict with each other.
  int lo = 0;
  int hi = GD_rank(g)[label_rank].n;
  cluster_limits(g, edge_rank, lpos, rpos, &lo, &hi);
  if (lo <= hi)
    pos = imax(lo, imin(pos, hi));
  label_limits(g, edge_rank, lpos, rpos, &lo, &hi);
  if (lo <= hi)
    pos = imax(lo, imin(pos, hi));
  return skip_dependent_labels(g, edge_rank, lpos, rpos, pos);
}

/* Create virtual node representing edge label between
 * actual ends of edge e.
 * This node is characterized by being virtual and having a non-NULL
 * ND_alg pointing to e.
 */
static void flat_node(edge_t *e) {
  double ypos, h2;
  graph_t *g;
  node_t *n, *vn;
  edge_t *ve;
  pointf dimen;

  if (ED_label(e) == NULL)
    return;
  g = dot_root(agtail(e));
  const int r = ND_rank(agtail(e));

  const int place = flat_limits(g, e);
  /* grab ypos = LL.y of label box before make_vn_slot() */
  if ((n = GD_rank(g)[r - 1].v[0]))
    ypos = ND_coord(n).y - GD_rank(g)[r - 1].ht1;
  else {
    n = GD_rank(g)[r].v[0];
    ypos = ND_coord(n).y + GD_rank(g)[r].ht2 + GD_ranksep(g);
  }
  vn = make_vn_slot(g, r - 1, place);
  dimen = ED_label(e)->dimen;
  if (GD_flip(g)) {
    SWAP(&dimen.x, &dimen.y);
  }
  ND_ht(vn) = dimen.y;
  h2 = ND_ht(vn) / 2;
  ND_lw(vn) = ND_rw(vn) = dimen.x / 2;
  ND_label(vn) = ED_label(e);
  ND_coord(vn).y = ypos + h2;
  ve = virtual_edge(vn, agtail(e), e); /* was NULL? */
  ED_tail_port(ve).p.x = -ND_lw(vn);
  ED_head_port(ve).p.x = ND_rw(agtail(e));
  ED_edge_type(ve) = FLATORDER;
  ve = virtual_edge(vn, aghead(e), e);
  ED_tail_port(ve).p.x = ND_rw(vn);
  ED_head_port(ve).p.x = ND_lw(aghead(e));
  ED_edge_type(ve) = FLATORDER;
  /* another assumed symmetry of ht1/ht2 of a label node */
  if (GD_rank(g)[r - 1].ht1 < h2)
    GD_rank(g)[r - 1].ht1 = h2;
  if (GD_rank(g)[r - 1].ht2 < h2)
    GD_rank(g)[r - 1].ht2 = h2;
  ND_alg(vn) = e;
}

static void abomination(graph_t *g) {
  int r;

  assert(GD_minrank(g) == 0);
  /* 3 = one for new rank, one for sentinel, one for off-by-one */
  r = GD_maxrank(g) + 3;
  rank_t *rptr = gv_recalloc(GD_rank(g), GD_maxrank(g) + 1, r, sizeof(rank_t));
  GD_rank(g) = rptr + 1;
  for (r = GD_maxrank(g); r >= 0; r--)
    GD_rank(g)[r] = GD_rank(g)[r - 1];
  GD_rank(g)[r].n = 0;
  GD_rank(g)[r].v = GD_rank(g)[r].av = gv_calloc(2, sizeof(node_t *));
  GD_rank(g)[r].an = 2;
  GD_rank(g)[r].flat = NULL;
  GD_rank(g)[r].ht1 = GD_rank(g)[r].ht2 = 1;
  GD_rank(g)[r].pht1 = GD_rank(g)[r].pht2 = 1;
  GD_minrank(g)--;
}

/* Check if tn and hn are adjacent.
 * If so, set adjacent bit on all related edges.
 * Assume e is flat.
 */
static void checkFlatAdjacent(edge_t *e) {
  node_t *tn = agtail(e);
  node_t *hn = aghead(e);
  int i, lo, hi;
  node_t *n;
  rank_t *rank;

  if (ND_order(tn) < ND_order(hn)) {
    lo = ND_order(tn);
    hi = ND_order(hn);
  } else {
    lo = ND_order(hn);
    hi = ND_order(tn);
  }
  rank = &GD_rank(dot_root(tn))[ND_rank(tn)];
  for (i = lo + 1; i < hi; i++) {
    n = rank->v[i];
    if ((ND_node_type(n) == VIRTUAL && ND_label(n)) ||
        ND_node_type(n) == NORMAL)
      break;
  }
  if (i == hi) { /* adjacent edge */
    do {
      ED_adjacent(e) = 1;
      e = ED_to_virt(e);
    } while (e);
  }
}

/* Process flat edges.
 * First, mark flat edges as having adjacent endpoints or not.
 *
 * Second, if there are edge labels, nodes are placed on ranks 0,2,4,...
 * If we have a labeled flat edge on rank 0, add a rank -1.
 *
 * Finally, create label information. Add a virtual label node in the
 * previous rank for each labeled, non-adjacent flat edge. If this is
 * done for any edge, return true, so that main code will reset y coords.
 * For labeled adjacent flat edges, store label width in representative edge.
 * FIX: We should take into account any extra height needed for the latter
 * labels.
 *
 * We leave equivalent flat edges in ND_other. Their ED_virt field should
 * still point to the class representative.
 */
int flat_edges(graph_t *g) {
  edge_t *e;

  for (node_t *n = GD_nlist(g); n; n = ND_next(n)) {
    if (ND_flat_out(n).list) {
      for (size_t j = 0; (e = ND_flat_out(n).list[j]); j++) {
        checkFlatAdjacent(e);
      }
    }
    for (size_t j = 0; j < ND_other(n).size; j++) {
      e = ND_other(n).list[j];
      if (ND_rank(aghead(e)) == ND_rank(agtail(e)))
        checkFlatAdjacent(e);
    }
  }

  if (GD_rank(g)[0].flat || GD_n_cluster(g) > 0) {
    bool found = false;
    for (int i = 0; !found && i < GD_rank(g)[0].n; i++) {
      node_t *const n = GD_rank(g)[0].v[i];
      for (size_t j = 0; !found && (e = ND_flat_in(n).list[j]); j++) {
        if (ED_label(e) && !ED_adjacent(e)) {
          abomination(g);
          found = true;
        }
      }
      for (size_t j = 0; !found && j < ND_other(n).size; j++) {
        e = ND_other(n).list[j];
        if (ED_label(e) && !ED_adjacent(e) && aghead(e) != agtail(e)) {
          abomination(g);
          found = true;
        }
      }
    }
  }

  rec_save_vlists(g);
  bool reset = false;
  for (node_t *n = GD_nlist(g); n; n = ND_next(n)) {
    /* if n is the tail of any flat edge, one will be in flat_out */
    if (ND_flat_out(n).list) {
      for (size_t i = 0; (e = ND_flat_out(n).list[i]); i++) {
        if (ED_label(e)) {
          if (ED_adjacent(e)) {
            ED_dist(e) =
                GD_flip(g) ? ED_label(e)->dimen.y : ED_label(e)->dimen.x;
          } else {
            reset = true;
            flat_node(e);
          }
        }
      }
      /* look for other flat edges with labels */
      for (size_t j = 0; j < ND_other(n).size; j++) {
        e = ND_other(n).list[j];
        if (ND_rank(agtail(e)) != ND_rank(aghead(e)))
          continue;
        if (agtail(e) == aghead(e))
          continue; /* skip loops */
        edge_t *le = e;
        while (ED_to_virt(le))
          le = ED_to_virt(le);
        ED_adjacent(e) = ED_adjacent(le);
        if (ED_label(e)) {
          if (ED_adjacent(e)) {
            const double lw =
                GD_flip(g) ? ED_label(e)->dimen.y : ED_label(e)->dimen.x;
            ED_dist(le) = MAX(lw, ED_dist(le));
          } else {
            reset = true;
            flat_node(e);
          }
        }
      }
    }
  }
  if (reset) {
    // This only exchanges labels with each other, so the extents of clusters,
    // which `make_vn_slot` has kept up to date, still hold. Do not recompute
    // them with `rec_reset_vlists`. It does not recognize the nodes that
    // `dot_concentrate` merged as belonging to a cluster.
    checkLabelOrder(g);
  }
  return reset;
}
