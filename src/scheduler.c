#include "scheduler.h"

#include <stdlib.h>

// ->opcode = opcount
// ->line   = max register number

int latencies[10] = {6, 6, 1, 1, 1, 3, 1, 1, 1, 1};

graph *compute_dg(record_t *block) {
  int opcount = block->opcode;
  graph *g = init_graph(opcount);

  int i = 0;
  for (record_t *op = block->next; op != block; op = op->next) {
    insert_node(g, op, i++);
  }

  insert_edge(&g->nodes[0], &g->nodes[1], DATA);
  insert_edge(&g->nodes[0], &g->nodes[2], SERIAL);
  insert_edge(&g->nodes[2], &g->nodes[3], CONFLICT);

  return g;
}

void compute_prios(graph *g) {
  for (int i = 0; i < g->size; i++) {
    node *n = &g->nodes[i];
    n->prio = i;
  }
}