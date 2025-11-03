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
    node *n = &g->nodes[i++];
    n->op = op;
    n->stat = UNREADY;
    n->outgoing_head = NULL;
    n->incoming_head = NULL;
  }

  insert_edge(&g->nodes[0], &g->nodes[1], DATA);
  insert_edge(&g->nodes[0], &g->nodes[2], DATA);
  insert_edge(&g->nodes[2], &g->nodes[3], DATA);

  make_dotfile(g);

  return g;
}