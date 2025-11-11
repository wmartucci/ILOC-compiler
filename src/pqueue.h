#include "graph.h"

typedef struct {
  int size;
  node *items[];
} pqueue;

pqueue *init_pqueue(int maxsize);
void enqueue(pqueue *pq, node *value);
node *dequeue(pqueue *pq);