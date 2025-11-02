#include "graph.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define BLKSIZE (2000 * sizeof(edge))

typedef struct block {
  edge *start;
  uintptr_t end;
  struct block *next;
} block;

block *headblock = NULL; // First block in block LL
block *curblock;         // Current block
edge *edgep;             // Current edge pointer

void addblock() {
  // Alloc block struct
  block *new = malloc(sizeof(block));
  if (new == NULL) {
    perror("malloc");
    exit(1);
  }

  if (headblock == NULL) {
    headblock = new;
  } else {
    curblock->next = new;
  }

  curblock = new;

  // Alloc memory for edges
  curblock->start = malloc(BLKSIZE);
  if (curblock->start == NULL) {
    perror("malloc");
    exit(1);
  }
  curblock->end = (uintptr_t)curblock->start + BLKSIZE;
  curblock->next = NULL;

  edgep = curblock->start;
}

node *init_graph(int size) {
  node *graph = calloc(size, sizeof(node));
  if (graph == NULL) {
    perror("calloc");
    exit(1);
  }

  return graph;
}

void free_graph(node graph[]) {
  /* Free nodes */
  free(graph);

  /* Free edges */
  if (headblock == NULL) {
    return;
  }

  block *cur = headblock;
  block *next;

  while (cur != NULL) {
    next = cur->next;
    free(cur->start);
    free(cur);
    cur = next;
  }
}

edge *newedge() {
  if (headblock == NULL || (uintptr_t)edgep >= curblock->end) {
    addblock();
  }
  return edgep++;
}

void insert_edge(node *src, node *snk, edgetype type) {
  edge *e = newedge();
  e->source = src;
  e->target = snk;
  e->type = type;

  e->next_out = src->outgoing_head;
  src->outgoing_head = e;

  e->next_in = snk->incoming_head;
  snk->incoming_head = e;
}

issue_delay delay(edgetype t) { return t == SERIAL ? ON_ISSUE : ON_RETIRE; }
