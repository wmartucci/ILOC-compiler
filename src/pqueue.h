#ifndef PQUEUE_H
#define PQUEUE_H

#include "graph.h"
#include <stdbool.h>

typedef struct {
  int maxsize;
  int size;
  node *items[];
} pqueue;

pqueue *init_pqueue(int maxsize);
void enqueue(pqueue *pq, node *value);
node *dequeue_at(pqueue *pq, int idx);
node *peek(pqueue *pq, int idx);
void ppq(pqueue *pq);

#endif