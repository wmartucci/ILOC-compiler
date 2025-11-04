#include "scheduler.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

int latencies[10] = {6, 6, 1, 1, 1, 3, 1, 1, 1, 1};

void handle_def(int vr, node *n, node **vr_to_node);
void handle_use(int vr, node *n, node **vr_to_node);
void add_antideps_load(node *n, node *last_store, node **reads_sls,
                       int *reads_end);
void add_antideps_output(node *n, node *last_store, node **last_outputp,
                         node **reads_sls, int *reads_end);
void add_antideps_store(node *n, node **last_storep, node **reads_sls,
                        int *reads_end);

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

  if (!reads_sls || !vr_to_node) {
    perror("malloc/calloc");
    exit(1);
  }

  graph *g = init_graph(opcount);

  int vr1;
  int vr2;
  int vr3;

  // DEF --> USE --> ANTI
  for (record_t *op = block->next; op != block; op = op->next) {
    node *n = insert_node(g, op);

    vr1 = op->operand1.virtual;
    vr2 = op->operand2.virtual;
    vr3 = op->operand3.virtual;

    switch (op->opcode) {
    /* MEMOPS */
    case LOAD:
      // def: 3
      // use: 1
      handle_def(vr3, n, vr_to_node);
      handle_use(vr1, n, vr_to_node);
      add_antideps_load(n, last_store, reads_sls, &reads_end);
      break;
    case OUTPUT:
      add_antideps_output(n, last_store, &last_output, reads_sls, &reads_end);
      break;
    case STORE:
      // use: 1, 3
      handle_use(vr1, n, vr_to_node);
      handle_use(vr3, n, vr_to_node);
      add_antideps_store(n, &last_store, reads_sls, &reads_end);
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
      handle_def(vr3, n, vr_to_node);
      handle_use(vr1, n, vr_to_node);
      if (vr2 != vr1) {
        handle_use(vr2, n, vr_to_node);
      }
      break;
    default:
      break;
    }
  }

  free(reads_sls);
  free(vr_to_node);
  return g;
}

void compute_prios(graph *g) {
  for (int i = 0; i < g->size; i++) {
    node *n = &g->nodes[i];
    n->prio = i;
  }
}

void handle_def(int vr, node *n, node **vr_to_node) { vr_to_node[vr] = n; }

void handle_use(int vr, node *n, node **vr_to_node) {
  insert_edge(n, vr_to_node[vr], DATA);
}

void add_antideps_load(node *n, node *last_store, node **reads_sls,
                       int *reads_end) {
  if (last_store != NULL) {
    // Conflict edge to most recent store
    insert_edge(n, last_store, CONFLICT);
  }
  reads_sls[(*reads_end)++] = n;
}

void add_antideps_output(node *n, node *last_store, node **last_outputp,
                         node **reads_sls, int *reads_end) {
  if (last_store != NULL) {
    // Conflict edge to most recent store
    insert_edge(n, last_store, CONFLICT);
  }
  reads_sls[(*reads_end)++] = n;

  node *last_output = *last_outputp;
  if (last_output != NULL) {
    // Serialization edge to most recent output
    insert_edge(n, last_output, SERIAL);
  }

  *last_outputp = n;
}

void add_antideps_store(node *n, node **last_storep, node **reads_sls,
                        int *reads_end) {
  node *last_store = *last_storep;

  if (last_store != NULL) {
    // Serialization edge to most recent store
    insert_edge(n, last_store, SERIAL);
  }

  // Serialization edges to all loads & ouputs since last store (or since
  // beginning)
  for (int i = 0; i < *reads_end; i++) {
    node *target = reads_sls[i];
    if (!has_target(n, target)) {
      insert_edge(n, target, SERIAL);
    }
  }

  // Reset reads terminator since we hit a new store
  *reads_end = 0;

  // Update last store value
  *last_storep = n;
}