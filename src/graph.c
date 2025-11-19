#include "graph.h"
#include "block.h"
#include "memwrap.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

int latencies[10] = {6, 6, 1, 1, 1, 3, 1, 1, 1, 1};
char *edgetypes[3] = {"Data", "Conflict", "Serial"};

int insert_idx = 0;

graph *init_graph(int size) {
  graph *graph = malloc(sizeof(graph) + size * sizeof(node));
  if (graph == NULL) {
    perror("malloc");
    exit(1);
  }

  graph->size = size;

  // Initialize all nodes to zero (sets pointers to NULL)
  memset(graph->nodes, 0, size * sizeof(node));

  return graph;
}

void free_graph(graph *g) {
  for (int i = 0; i < g->size; i++) {
    free(g->nodes[i].targets);
    free(g->nodes[i].parents);
    free(g->nodes[i].edgetypes);
    free(g->nodes[i].partypes);
  }

  /* Free nodes */
  free(g);
}

void alloc_edges(node *n, int ct) {
  n->numedges = ct;
  n->targets = malloc(ct * sizeof(int));
  n->edgetypes = malloc(ct * sizeof(edgetype));

  if (!n->targets || !n->edgetypes) {
    perror("malloc");
    exit(1);
  }
}

void alloc_parents(node *n, int ct) {
  n->numparents = ct;
  n->parents = malloc(ct * sizeof(int));
  n->partypes = malloc(ct * sizeof(edgetype));

  if (!n->parents || !n->partypes) {
    perror("malloc");
    exit(1);
  }
}

void insert_edge(node *src, node *snk, int idx, edgetype type) {
  src->targets[idx] = snk->idx;
  src->edgetypes[idx] = type;
}

node *insert_node(graph *g, record_t *op, int idx) {
  node *n = &g->nodes[insert_idx++];

  n->numedges = 0;
  n->targets = 0;
  n->edgetypes = NULL;
  n->numparents = 0;
  n->parents = NULL;
  n->partypes = NULL;
  n->idx = idx;
  n->op = op;
  n->stat = UNREADY;
  n->prio = 0;

  return n;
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
  edgetype et;
  node *snk;

  for (int i = 0; i < graph->size; i++) {
    n = graph->nodes[i];
    opnum = n.op->line;

    for (int j = 0; j < n.numedges; j++) {
      snk = &graph->nodes[n.targets[j]];

      et = n.edgetypes[j];

      fprintf(file, "%d -> %d [label = \"%s", opnum, snk->op->line,
              edgetypes[et]);
      if (et == DATA) {
        fprintf(file, ", vr%d", snk->op->operand3.virtual);
      }
      fprintf(file, "\"];\n");
    }
  }

  fprintf(file, "}");

  fclose(file);
}

int *compute_maxpaths(graph *g) {
  int n = g->size;

  int *maxpaths = calloc(n, sizeof(int));

  for (int i = n - 1; i >= 0; i--) {
    node *curr = &g->nodes[i];
    int lat = latencies[curr->op->opcode];

    for (int j = 0; j < curr->numparents; j++) {
      int currpath = lat + maxpaths[curr->parents[j]];
      if (currpath > maxpaths[i]) {
        maxpaths[i] = currpath;
      }
    }
  }

  return maxpaths;
}