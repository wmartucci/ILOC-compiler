#include "scheduler.h"
#include "block.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

int latencies[10] = {6, 6, 1, 1, 1, 3, 1, 1, 1, 1};

void handle_def(int vr, node *n, node **vr_to_node);
void handle_use(int vr, node *n, node **vr_to_node, int *edgeidx);
void add_antideps_load(node *n, node *last_store, node **reads_sls,
                       int *reads_end, int *edgeidx);
void add_antideps_output(node *n, node *last_store, node **last_outputp,
                         node **reads_sls, int *reads_end, int *edgeidx);
void add_antideps_store(node *n, node **last_storep, node **reads_sls,
                        int *reads_end, int *edgeidx, int vr1, int vr3);
bool valid_serial(node **reads_sls, int i, int vr1, int vr3);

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
      handle_use(vr1, n, vr_to_node, &edgeidx);
      add_antideps_load(n, last_store, reads_sls, &reads_end, &edgeidx);
      break;
    case OUTPUT:
      edgect += last_store != NULL ? 1 : 0;
      edgect += last_output != NULL ? 1 : 0;
      alloc_edges(n, edgect);

      add_antideps_output(n, last_store, &last_output, reads_sls, &reads_end,
                          &edgeidx);
      break;
    case STORE:
      // use: 1, 3
      edgect += last_store != NULL ? 3 : 2;

      // Count serialization edges to loads/outputs since last store
      for (int i = 0; i < reads_end; i++) {
        if (valid_serial(reads_sls, i, vr1, vr3)) {
          edgect++;
        }
      }
      alloc_edges(n, edgect);

      handle_use(vr1, n, vr_to_node, &edgeidx);
      handle_use(vr3, n, vr_to_node, &edgeidx);
      add_antideps_store(n, &last_store, reads_sls, &reads_end, &edgeidx, vr1,
                         vr3);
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
      alloc_edges(n, 2);

      handle_def(vr3, n, vr_to_node);
      handle_use(vr1, n, vr_to_node, &edgeidx);
      if (vr2 != vr1) {
        handle_use(vr2, n, vr_to_node, &edgeidx);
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

void compute_prios(graph *g) {}

void handle_def(int vr, node *n, node **vr_to_node) { vr_to_node[vr] = n; }

void handle_use(int vr, node *n, node **vr_to_node, int *edgeidx) {
  insert_edge(n, vr_to_node[vr], (*edgeidx)++, DATA);
}

void add_antideps_load(node *n, node *last_store, node **reads_sls,
                       int *reads_end, int *edgeidx) {
  if (last_store != NULL) {
    // Conflict edge to most recent store
    insert_edge(n, last_store, (*edgeidx)++, CONFLICT);
  }
  reads_sls[(*reads_end)++] = n;
}

void add_antideps_output(node *n, node *last_store, node **last_outputp,
                         node **reads_sls, int *reads_end, int *edgeidx) {
  if (last_store != NULL) {
    // Conflict edge to most recent store
    insert_edge(n, last_store, (*edgeidx)++, CONFLICT);
  }
  reads_sls[(*reads_end)++] = n;

  node *last_output = *last_outputp;
  if (last_output != NULL) {
    // Serialization edge to most recent output
    insert_edge(n, last_output, (*edgeidx)++, SERIAL);
  }

  *last_outputp = n;
}

void add_antideps_store(node *n, node **last_storep, node **reads_sls,
                        int *reads_end, int *edgeidx, int vr1, int vr3) {
  node *last_store = *last_storep;

  if (last_store != NULL) {
    // Serialization edge to most recent store
    insert_edge(n, last_store, (*edgeidx)++, SERIAL);
  }

  // Serialization edges to all loads & ouputs since last store (or since
  // beginning)
  for (int i = 0; i < *reads_end; i++) {
    if (valid_serial(reads_sls, i, vr1, vr3)) {
      insert_edge(n, reads_sls[i], (*edgeidx)++, SERIAL);
    }
  }

  // Reset reads terminator since we hit a new store
  *reads_end = 0;

  // Update last store value
  *last_storep = n;
}

bool valid_serial(node **reads_sls, int i, int vr1, int vr3) {
  int read_def_vr = reads_sls[i]->op->operand3.virtual;
  return (read_def_vr != vr1 && read_def_vr != vr3);
}