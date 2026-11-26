
/*************************************************************************
 * Copyright (c) 2011 AT&T Intellectual Property
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the Eclipse Public License v2.0
 * which accompanies this distribution, and is available at
 * https://www.eclipse.org/org/documents/epl-2.0/EPL-2.0.html
 *
 * Contributors: Details at https://graphviz.org
 *************************************************************************/

#pragma once

#include <ortho/structures.h>
#include <stdbool.h>
#include <stddef.h>

typedef struct snode snode;
typedef struct sedge sedge;

/** @brief a node of search graph @ref sgraph,
 * is created as a border segment between two adjusted cells of type @ref cell.
 *
 * Nodes and a search graph are created by functions @ref mkMazeGraph, @ref
 * findSVert and @ref createSNode.
 */

struct snode {
  int n_val;
  size_t n_idx;
  snode *n_dad;
  sedge *n_edge;
  short n_adj;
  short save_n_adj;
  struct cell
      *cells[2]; ///< [0] - left or botom, [1] - top or right adjusted cell

  /** @brief edges incident on this node
   * -- stored as indices of the edges array in the graph
   */
  int *adj_edge_list;
  size_t index;
  bool isVert; /* true if node corresponds to vertical segment */
};

struct sedge {
  double weight; /* weight of edge */
  int cnt;       /* paths using edge */
                 /* end-points of the edge
                  * -- stored as indices of the nodes vector in the graph
                  */
  size_t v1, v2;
};

typedef struct {
  size_t nnodes;
  int nedges;
  size_t save_nnodes;
  int save_nedges;
  snode *nodes;
  sedge *edges;
} sgraph;

/// state for a priority queue
typedef struct pq pq_t;

void reset(sgraph *);
void gsave(sgraph *);
sgraph *createSGraph(size_t);
void freeSGraph(sgraph *);
void initSEdges(sgraph *g, size_t maxdeg);
int shortPath(pq_t *pq, sgraph *g, snode *from, snode *to);
snode *createSNode(sgraph *);
sedge *createSEdge(sgraph *g, snode *v0, snode *v1, double wt);
