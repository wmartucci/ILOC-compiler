#include "scheduler.h"
#include "block.h"
#include "memwrap.h"
#include "sets.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EXACT_ANSCESTORS (false)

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
void print_ops(node *f0, node *f1);
bool node_is_ready(graph *g, node *n);
void release_ready_parents(graph *g, node *n, ready_set *ready);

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
  int *counts =
      EXACT_ANSCESTORS ? compute_ancestors(g) : compute_ancestors_dup(g);
  int *maxpaths = compute_maxpaths(g);
  for (int i = 0; i < g->size; i++) {
    g->nodes[i].prio = counts[i] + 10 * maxpaths[i];
  }
  free(counts);
  free(maxpaths);
}

void schedule(graph *g) {
  int sz = g->size;

  // Initialize the ready set
  ready_set ready = {0};
  init_ready_set(&ready, sz);

  // Put all leaves in ready set
  for (int i = 0; i < sz; i++) {
    node *n = &g->nodes[i];
    if (n->numedges == 0) {
      ready_add(&ready, n);
    }
  }

  // Initialize active set
  node_list active = {0};
  init_node_list(&active, sz);

  int cycle = 1;

  // For each node, stores cycle in which it retires
  int *endcycles = Malloc(sz * sizeof(int));

  // Ensures both FUs don't perform output in same cycle
  bool output_used;

  while (!ready_is_empty(&ready) || !list_is_empty(&active)) {
    output_used = false;

    // Select operations for FUs
    node *f0 = pop_for_f0(&ready, &output_used);
    if (f0 != NULL) {
      endcycles[f0->idx] = cycle + latencies[f0->op->opcode];
      list_add(&active, f0, ACTIVE);
    }

    node *f1 = pop_for_f1(&ready, &output_used);
    if (f1 != NULL) {
      endcycles[f1->idx] = cycle + latencies[f1->op->opcode];
      list_add(&active, f1, ACTIVE);
    }

    print_ops(f0, f1);

    cycle++;

    /* Retire completed ops and update ready list */
    for (int i = 0; i < active.size; i++) {
      node *n = active.nodes[i];

      // Check if n retired
      if (endcycles[n->idx] > cycle) {
        continue;
      }
      n->stat = RETIRED;
      list_remove_at(&active, i);
      /* Accounts for the way list_remove_at works: replaces the victim (at
       * index i) with the last element and decrements the size. Hence we want
       * to examine the element at this same index in the next iteration
       * because it will be the former last element of the list. */
      i--;

      // Check readiness of all ops that depend on n
      release_ready_parents(g, n, &ready);
    }

    /* Move early releases to ready set */
    for (int i = 0; i < active.size; i++) {
      node *n = active.nodes[i];

      if (n->op->opcode == LOAD || n->op->opcode == STORE || n->op->opcode == OUTPUT) {
        release_ready_parents(g, n, &ready);
      }
    }
  }

  free(endcycles);
  free_ready_set(&ready);
  free_node_list(&active);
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

void print_ops(node *f0, node *f1) {
  printf("[ ");
  if (f0) {
    fprintop(stdout, f0->op);
  } else {
    printf("nop");
  }

  printf(" ; ");

  if (f1) {
    fprintop(stdout, f1->op);
  } else {
    printf("nop");
  }

  printf(" ]\n");
}

bool node_is_ready(graph *g, node *n) {
  for (int i = 0; i < n->numedges; i++) {
    edgetype et = n->edgetypes[i];

    int child_idx = n->targets[i];
    node *child = &g->nodes[child_idx];

    if (child->stat != RETIRED && !(et == SERIAL && child->stat == ACTIVE)) {
      return false;
    }
  }
  return true;
}

void pactive(node_list *active, int *endcycles) {
  printf("[");
  for (int i = 0; i < active->size; i++) {
    node *n = active->nodes[i];
    printf("(%d, %d)", n->op->line, endcycles[n->idx]);

    if (i < active->size - 1) {
      printf(", ");
    }
  }
  printf("]\n");
}

void release_ready_parents(graph *g, node *n, ready_set *ready) {
  for (int i = 0; i < n->numparents; i++) {
    /* If we didn't retire n, we're only interested in parents with a serial
     * edge. Parents with non-serial edges to n are plainly unready. */
    if (n->stat == ACTIVE && n->partypes[i] != SERIAL) {
      continue;
    }

    node *n_parent = &g->nodes[n->parents[i]];

    if (n_parent->stat == UNREADY && node_is_ready(g, n_parent)) {
      ready_add(ready, n_parent);
    }
  }
}