#include "scheduler.h"
#include "block.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EXACT_ANSCESTORS (true)

typedef struct {
  node **nodes;
  int size;
} activeset;

void active_add(activeset *active, node *n);
void active_remove_at(activeset *active, int index);

void handle_def(int vr, node *n, node **vr_to_node);
void handle_use(int vr, node *n, node **vr_to_node, int *edgeidx,
                int *parent_cts);
void add_antideps_load(node *n, node *last_store, node **reads_sls,
                       int *reads_end, int *edgeidx, int *parent_cts);
void add_antideps_output(node *n, node *last_store, node **last_outputp,
                         node **reads_sls, int *reads_end, int *edgeidx,
                         int *parent_cts);
void add_antideps_store(node *n, node **last_storep, node **reads_sls,
                        int *reads_end, int *edgeidx, int vr1, int vr3,
                        int *parent_cts);

graph *compute_dg(record_t *block) {
  // block->opcode = number of operations
  int opcount = block->opcode;

  // block->line = max VR number
  int numregs = block->line + 1;

  // reads_sls: [node *] = loads/outputs since last store
  node **reads_sls = malloc(opcount * sizeof(node *));

  // acts as the '\0' for reads_sls
  int reads_end = 0;

  node *last_store = NULL;
  node *last_output = NULL;

  // [node *]
  node **vr_to_node = calloc(numregs, sizeof(node *));

  int *parent_cts = calloc(opcount, sizeof(int));

  int *parent_indices = calloc(opcount, sizeof(int));

  if (!reads_sls || !vr_to_node || !parent_cts || !parent_indices) {
    perror("malloc/calloc");
    exit(1);
  }

  graph *g = init_graph(opcount);

  int vr1;
  int vr2;
  int vr3;

  int idx = 0;
  int edgeidx;
  int edgect;

  for (record_t *op = block->next; op != block; op = op->next) {
    node *n = insert_node(g, op, idx++);

    vr1 = op->operand1.virtual;
    vr2 = op->operand2.virtual;
    vr3 = op->operand3.virtual;

    edgeidx = 0;
    edgect = 0;

    switch (op->opcode) {
    /* MEMOPS */
    case LOAD:
      // def: 3
      // use: 1
      edgect += last_store != NULL ? 2 : 1;
      alloc_edges(n, edgect);

      handle_def(vr3, n, vr_to_node);
      handle_use(vr1, n, vr_to_node, &edgeidx, parent_cts);
      add_antideps_load(n, last_store, reads_sls, &reads_end, &edgeidx,
                        parent_cts);
      break;
    case OUTPUT:
      edgect += last_store != NULL ? 1 : 0;
      edgect += last_output != NULL ? 1 : 0;
      alloc_edges(n, edgect);

      add_antideps_output(n, last_store, &last_output, reads_sls, &reads_end,
                          &edgeidx, parent_cts);
      break;
    case STORE:
      // use: 1, 3
      edgect += (vr1 != vr3) ? 2 : 1;
      edgect += last_store != NULL ? 1 : 0;

      // Count serialization edges to loads/outputs since last store
      for (int i = 0; i < reads_end; i++) {
        record_t *op = reads_sls[i]->op;
        int targ_def_vr = op->operand3.virtual;
        if (op->opcode != LOAD || (vr1 != targ_def_vr && vr3 != targ_def_vr)) {
          edgect++;
        }
      }
      alloc_edges(n, edgect);

      handle_use(vr1, n, vr_to_node, &edgeidx, parent_cts);
      if (vr1 != vr3) {
        handle_use(vr3, n, vr_to_node, &edgeidx, parent_cts);
      }
      add_antideps_store(n, &last_store, reads_sls, &reads_end, &edgeidx, vr1,
                         vr3, parent_cts);
      break;

    /* OTHER */
    case LOADI:
      // def: 3
      handle_def(vr3, n, vr_to_node);
      break;
    case ADD:
    case SUB:
    case MULT:
    case LSHIFT:
    case RSHIFT:
      // def: 3
      // use: 1, 2
      edgect += (vr2 != vr1) ? 2 : 1;
      alloc_edges(n, edgect);

      handle_def(vr3, n, vr_to_node);
      handle_use(vr1, n, vr_to_node, &edgeidx, parent_cts);
      if (vr2 != vr1) {
        handle_use(vr2, n, vr_to_node, &edgeidx, parent_cts);
      }
      break;
    default:
      break;
    }
  }

  /* Fill parent arrays */
  for (int i = 0; i < g->size; i++) {
    int ct = parent_cts[i];
    node *n = &g->nodes[i];

    // Allocate THIS node's parent array
    alloc_parents(n, ct);

    // Add this node to all children's "parents" arrays
    for (int j = 0; j < n->numedges; j++) {
      int targidx = n->targets[j];
      int et = n->edgetypes[j];
      node *target = &g->nodes[targidx];

      int *paridxp = &parent_indices[targidx];
      target->parents[*paridxp] = n->idx;
      target->partypes[*paridxp] = et;
      (*paridxp)++;
    }
  }

  free(parent_cts);
  free(parent_indices);
  free(reads_sls);
  free(vr_to_node);
  return g;
}

void compute_prios(graph *g) {
  int *counts = EXACT_ANSCESTORS ? compute_ancestors(g) : compute_ancestors_dup(g);
  int *maxpaths = compute_maxpaths(g);
  for (int i = 0; i < g->size; i++) {
    g->nodes[i].prio = counts[i] + 10 * maxpaths[i];
  }
  free(counts);
  free(maxpaths);
}

void schedule(graph *g) {
  int sz = g->size;

  // Current cycle
  // int cycle = 1;

  // Maps node index to the cycle in which it retires
  // int *endcycles = calloc(sz, sizeof(int));

  // Populate ready list with leaves
  // pqueue *ready = init_pqueue(sz);
  for (int i = 0; i < sz; i++) {
    node *n = &g->nodes[i];
    // Topo order ensures no leaves occur after first non-leaf
    // if (n->numedges == 0) {
    // enqueue(ready, n);
    // } else {
    //   break;
    // }
  }

  // Initialize active set
  // activeset active = {NULL, 0};
  // active.nodes = malloc(sz * sizeof(node *));

  // // Used so both FUs don't do output
  // bool output_flag;

  // // while (ready->size > 0 || active.size > 0) {

  // //   // FU1

  // //   // FU2
  // // }

  // free(active.nodes);
  // free(endcycles);
  // free(ready);
}

void handle_def(int vr, node *n, node **vr_to_node) { vr_to_node[vr] = n; }

void handle_use(int vr, node *n, node **vr_to_node, int *edgeidx,
                int *parent_cts) {
  insert_edge(n, vr_to_node[vr], (*edgeidx)++, DATA);
  parent_cts[vr_to_node[vr]->idx]++;
}

void add_antideps_load(node *n, node *last_store, node **reads_sls,
                       int *reads_end, int *edgeidx, int *parent_cts) {
  if (last_store != NULL) {
    // Conflict edge to most recent store
    insert_edge(n, last_store, (*edgeidx)++, CONFLICT);
    parent_cts[last_store->idx]++;
  }
  reads_sls[(*reads_end)++] = n;
}

void add_antideps_output(node *n, node *last_store, node **last_outputp,
                         node **reads_sls, int *reads_end, int *edgeidx,
                         int *parent_cts) {
  if (last_store != NULL) {
    // Conflict edge to most recent store
    insert_edge(n, last_store, (*edgeidx)++, CONFLICT);
    parent_cts[last_store->idx]++;
  }
  reads_sls[(*reads_end)++] = n;

  node *last_output = *last_outputp;
  if (last_output != NULL) {
    // Serialization edge to most recent output
    insert_edge(n, last_output, (*edgeidx)++, SERIAL);
    parent_cts[last_output->idx]++;
  }

  *last_outputp = n;
}

void add_antideps_store(node *n, node **last_storep, node **reads_sls,
                        int *reads_end, int *edgeidx, int vr1, int vr3,
                        int *parent_cts) {
  node *last_store = *last_storep;

  if (last_store != NULL) {
    // Serialization edge to most recent store
    insert_edge(n, last_store, (*edgeidx)++, SERIAL);
    parent_cts[last_store->idx]++;
  }

  // Serialization edges to all loads & ouputs since last store (or since
  // beginning)
  for (int i = 0; i < *reads_end; i++) {
    record_t *op = reads_sls[i]->op;
    int targ_def_vr = op->operand3.virtual;
    if (op->opcode != LOAD || (vr1 != targ_def_vr && vr3 != targ_def_vr)) {
      insert_edge(n, reads_sls[i], (*edgeidx)++, SERIAL);
      parent_cts[reads_sls[i]->idx]++;
    }
  }

  // Reset reads terminator since we hit a new store
  *reads_end = 0;

  // Update last store value
  *last_storep = n;
}

void active_add(activeset *active, node *n) {
  active->nodes[active->size++] = n;
}

void active_remove_at(activeset *active, int index) {
  active->nodes[index] = active->nodes[--active->size];
}