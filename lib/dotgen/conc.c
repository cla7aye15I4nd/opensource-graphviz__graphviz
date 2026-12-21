/*************************************************************************
 * Copyright (c) 2011 AT&T Intellectual Property
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the Eclipse Public License v2.0
 * which accompanies this distribution, and is available at
 * https://www.eclipse.org/org/documents/epl-2.0/EPL-2.0.html
 *
 * Contributors: Details at https://graphviz.org
 *************************************************************************/

/*
 *	build edge_t concentrators for parallel edges with a common endpoint
 */

#include "config.h"

#include <dotgen/dot.h>
#include <stdbool.h>
#include <util/gv_math.h>

#define UP 0
#define DOWN 1

static bool samedir(edge_t *e, edge_t *f) {
  edge_t *e0, *f0;

  for (e0 = e; e0 != NULL && ED_edge_type(e0) != NORMAL; e0 = ED_to_orig(e0))
    ;
  if (e0 == NULL)
    return false;
  for (f0 = f; f0 != NULL && ED_edge_type(f0) != NORMAL; f0 = ED_to_orig(f0))
    ;
  if (f0 == NULL)
    return false;
  if (ED_conc_opp_flag(e0))
    return false;
  if (ED_conc_opp_flag(f0))
    return false;
  return ((ND_rank(agtail(f0)) - ND_rank(aghead(f0))) *
              (ND_rank(agtail(e0)) - ND_rank(aghead(e0))) >
          0);
}

static bool downcandidate(node_t *v) {
  return ND_node_type(v) == VIRTUAL && ND_in(v).size == 1 &&
         ND_out(v).size == 1 && ND_label(v) == NULL;
}

static bool bothdowncandidates(node_t *u, node_t *v) {
  edge_t *e, *f;
  e = ND_in(u).list[0];
  f = ND_in(v).list[0];
  if (downcandidate(v) && agtail(e) == agtail(f)) {
    return samedir(e, f) && portcmp(ED_tail_port(e), ED_tail_port(f)) == 0;
  }
  return false;
}

static bool upcandidate(node_t *v) {
  return ND_node_type(v) == VIRTUAL && ND_out(v).size == 1 &&
         ND_in(v).size == 1 && ND_label(v) == NULL;
}

static bool bothupcandidates(node_t *u, node_t *v) {
  edge_t *e, *f;
  e = ND_out(u).list[0];
  f = ND_out(v).list[0];
  if (upcandidate(v) && aghead(e) == aghead(f)) {
    return samedir(e, f) && portcmp(ED_head_port(e), ED_head_port(f)) == 0;
  }
  return false;
}

/// update the clusters of `g` for merging nodes on rank `r`
///
/// A cluster containing any of the merged nodes contains the resulting node.
///
/// @param g Graph whose clusters to update
/// @param r Rank being merged
/// @param lpos Position of the node being merged into
/// @param rpos Position of the last node being merged
static void shrink_clusters(graph_t *g, int r, int lpos, int rpos) {
  for (int c = 1; c <= GD_n_cluster(g); c++) {
    graph_t *const clust = GD_clust(g)[c];
    if (r < GD_minrank(clust) || r > GD_maxrank(clust))
      continue;
    rank_t *const rk = &GD_rank(clust)[r];
    if (rk->n > 0) {
      const int first = ND_order(rk->v[0]);
      const int last = first + rk->n - 1;
      const int new_first = first - imax(0, imin(first, rpos) - lpos);
      const int new_last = last - imax(0, imin(last, rpos) - lpos);
      rk->v = GD_rank(dot_root(g))[r].v + new_first;
      rk->n = new_last - new_first + 1;
    }
    shrink_clusters(clust, r, lpos, rpos);
  }
}

static void mergevirtual(graph_t *g, int r, int lpos, int rpos, int dir) {
  int k;
  node_t *left;
  edge_t *e, *f, *e0;

  shrink_clusters(g, r, lpos, rpos);
  left = GD_rank(g)[r].v[lpos];
  /* merge all right nodes into the leftmost one */
  for (int i = lpos + 1; i <= rpos; i++) {
    node_t *const right = GD_rank(g)[r].v[i];
    if (dir == DOWN) {
      while ((e = ND_out(right).list[0])) {
        for (k = 0; (f = ND_out(left).list[k]); k++)
          if (aghead(f) == aghead(e) &&
              portcmp(ED_head_port(f), ED_head_port(e)) == 0)
            break;
        if (f == NULL)
          f = virtual_edge(left, aghead(e), e);
        while ((e0 = ND_in(right).list[0])) {
          merge_oneway(e0, f);
          delete_fast_edge(e0);
        }
        delete_fast_edge(e);
      }
    } else {
      while ((e = ND_in(right).list[0])) {
        for (k = 0; (f = ND_in(left).list[k]); k++)
          if (agtail(f) == agtail(e) &&
              portcmp(ED_tail_port(f), ED_tail_port(e)) == 0)
            break;
        if (f == NULL)
          f = virtual_edge(agtail(e), left, e);
        while ((e0 = ND_out(right).list[0])) {
          merge_oneway(e0, f);
          delete_fast_edge(e0);
        }
        delete_fast_edge(e);
      }
    }
    assert(ND_in(right).size + ND_out(right).size == 0);
    delete_fast_node(g, right);
  }
  k = lpos + 1;
  for (int i = rpos + 1; i < GD_rank(g)[r].n; ++i) {
    node_t *const n = GD_rank(g)[r].v[k] = GD_rank(g)[r].v[i];
    ND_order(n) = k;
    k++;
  }
  GD_rank(g)[r].n = k;
  GD_rank(g)[r].v[k] = NULL;
}

void dot_concentrate(graph_t *g) {
  int r, leftpos, rightpos;
  node_t *left, *right;

  if (GD_maxrank(g) - GD_minrank(g) <= 1)
    return;
  /* this is the downward looking pass. r is a candidate rank. */
  for (r = 1; GD_rank(g)[r + 1].n; r++) {
    for (leftpos = 0; leftpos < GD_rank(g)[r].n; leftpos++) {
      left = GD_rank(g)[r].v[leftpos];
      if (!downcandidate(left))
        continue;
      for (rightpos = leftpos + 1; rightpos < GD_rank(g)[r].n; rightpos++) {
        right = GD_rank(g)[r].v[rightpos];
        if (!bothdowncandidates(left, right))
          break;
      }
      if (rightpos - leftpos > 1)
        mergevirtual(g, r, leftpos, rightpos - 1, DOWN);
    }
  }
  /* this is the corresponding upward pass */
  while (r > 0) {
    for (leftpos = 0; leftpos < GD_rank(g)[r].n; leftpos++) {
      left = GD_rank(g)[r].v[leftpos];
      if (!upcandidate(left))
        continue;
      for (rightpos = leftpos + 1; rightpos < GD_rank(g)[r].n; rightpos++) {
        right = GD_rank(g)[r].v[rightpos];
        if (!bothupcandidates(left, right))
          break;
      }
      if (rightpos - leftpos > 1)
        mergevirtual(g, r, leftpos, rightpos - 1, UP);
    }
    r--;
  }
  rec_save_vlists(g);
}
