/// @file
/// @brief test case for freeing a layout after adding to the graph
/// (see test_regression.py:test_173_gvc())

#include <assert.h>
#include <graphviz/cgraph.h>
#include <graphviz/gvc.h>
#include <stddef.h>
#include <stdio.h>

#ifdef NDEBUG
#error "this code is not intended to be compiled with assertions disabled"
#endif

int main(int argc, char **argv) {
  assert(argc == 2);
  const char *const engine = argv[1];

  GVC_t *const gvc = gvContext();
  assert(gvc != NULL);

  Agraph_t *const g = agmemread("digraph { a -> b }");
  assert(g != NULL);
  assert(gvLayout(gvc, g, engine) == 0);

  // add objects that the first layout never saw
  Agnode_t *const c = agnode(g, "c", 1);
  assert(c != NULL);
  assert(agedge(g, agnode(g, "a", 0), c, NULL, 1) != NULL);

  // freeing the old layout should not read layout data the new objects lack
  assert(gvFreeLayout(gvc, g) == 0);

  // a new layout should cover the new objects
  assert(gvLayout(gvc, g, engine) == 0);
  assert(gvRender(gvc, g, "dot", stdout) == 0);

  assert(gvFreeLayout(gvc, g) == 0);
  agclose(g);
  return gvFreeContext(gvc);
}
