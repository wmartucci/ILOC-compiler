#include "graph.h"
#include "block.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *edgetypes[3] = {"Data", "Conflict", "Serial"};

blocklist *bl;
int insert_idx = 0;

graph *init_graph(int size) {
  graph *graph = malloc(sizeof(graph) + size * sizeof(node));
  if (graph == NULL) {
    perror("malloc");
    exit(1);
  }

  graph->size = size;
  bl = new_blocklist(sizeof(edge), 2000);

  return graph;
}

void free_graph(graph *graph) {
  /* Free nodes */
  free(graph);

  free_blocklist(bl);
}

void insert_edge(node *src, node *snk, edgetype type) {
  edge *e = balloc(bl, false);
  e->source = src;
  e->target = snk;
  e->type = type;

  e->next_out = src->outgoing_head;
  src->outgoing_head = e;

  e->next_in = snk->incoming_head;
  snk->incoming_head = e;
}

node *insert_node(graph *g, record_t *op, int idx) {
  node *n = &g->nodes[insert_idx++];

  n->idx = idx;
  n->op = op;
  n->stat = UNREADY;
  n->prio = 0;
  n->outgoing_head = NULL;
  n->incoming_head = NULL;

  return n;
}

bool has_target(node *n, node *target) {
  for (edge *e = n->outgoing_head; e != NULL; e = e->next_out) {
    if (e->target == target) {
      return true;
    }
  }
  return false;
}

issue_delay delay(edgetype t) { return t == SERIAL ? ON_ISSUE : ON_RETIRE; }

void fprintop(FILE *file, record_t *op) {
  int s1 = op->operand1.source;
  int r1 = op->operand1.virtual;
  int r2 = op->operand2.virtual;
  int r3 = op->operand3.virtual;

  fprintf(file, "%s ", opcodes[op->opcode]);

  switch (op->opcode) {
  case LOAD:
  case STORE:
    fprintf(file, "r%d => r%d", r1, r3);
    break;
  case LOADI:
    fprintf(file, "%d => r%d", s1, r3);
    break;
  case ADD:
  case SUB:
  case MULT:
  case LSHIFT:
  case RSHIFT:
    fprintf(file, "r%d, r%d => r%d", r1, r2, r3);
    break;
  case OUTPUT:
    fprintf(file, "%d", s1);
    break;
  default:
    break;
  }
}

void make_dotfile(graph *graph, char *filename) {
  // Extract just the filename from the path
  char *base = filename;
  for (char *p = filename; *p != '\0'; p++) {
    if (*p == '/' || *p == '\\') {
      base = p + 1;
    }
  }

  // Remove the .i extension if present
  char basename[256];
  snprintf(basename, sizeof(basename), "%s", base);
  char *dot = strrchr(basename, '.');
  if (dot != NULL) {
    *dot = '\0';
  }

  // Construct output filename in the dot/ directory
  char output_filename[512];
  snprintf(output_filename, sizeof(output_filename),
           "/storage-home/w/wam4/comp412/lab3/dot/_%s.dot", basename);

  FILE *file = fopen(output_filename, "w");
  if (file == NULL) {
    perror("fopen");
    exit(1);
  }

  node n;
  int opnum;

  fprintf(file, "digraph DG {\n");

  // Nodes
  for (int i = 0; i < graph->size; i++) {
    n = graph->nodes[i];
    opnum = n.op->line;

    fprintf(file, "%d [label = \"%d: ", opnum, opnum);
    fprintop(file, n.op);
    fprintf(file, "\nprio: %d", n.prio);
    fprintf(file, "\"];\n");
  }

  // Edges
  int snk_opnum;
  edgetype et;

  for (int i = 0; i < graph->size; i++) {
    n = graph->nodes[i];
    opnum = n.op->line;

    for (edge *e = n.outgoing_head; e != NULL; e = e->next_out) {
      snk_opnum = e->target->op->line;
      et = e->type;

      fprintf(file, "%d -> %d [label = \"%s", opnum, snk_opnum, edgetypes[et]);
      if (et == DATA) {
        fprintf(file, ", vr%d", e->target->op->operand3.virtual);
      }
      fprintf(file, "\"];\n");
    }
  }

  fprintf(file, "}");

  fclose(file);
}
