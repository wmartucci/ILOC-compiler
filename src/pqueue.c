#include "pqueue.h"
#include <stdio.h>
#include <stdlib.h>

pqueue *init_pqueue(int maxsize) {
  pqueue *pq = malloc(sizeof(pqueue) + maxsize * sizeof(node *));
  if (!pq) {
    perror("malloc");
    exit(1);
  }

  return pq;
}

// Swaps two nodes
void swap(node **a, node **b) {
  node *temp = *a;
  *a = *b;
  *b = temp;
}

// Maintains heap property during insertion
void heapify_up(pqueue *pq, int index) {
  if (index && pq->items[(index - 1) / 2]->prio > pq->items[index]->prio) {
    swap(&pq->items[(index - 1) / 2], &pq->items[index]);
    heapify_up(pq, (index - 1) / 2);
  }
}

// Adds an item to the queue
void enqueue(pqueue *pq, node *value) {
  pq->items[pq->size++] = value;
  heapify_up(pq, pq->size - 1);
}

// Maintains heap property during deletion
void heapify_down(pqueue *pq, int index) {
  int smallest = index;
  int left = 2 * index + 1;
  int right = 2 * index + 2;

  if (left < pq->size && pq->items[left]->prio < pq->items[smallest]->prio)
    smallest = left;

  if (right < pq->size && pq->items[right]->prio < pq->items[smallest]->prio)
    smallest = right;

  if (smallest != index) {
    swap(&pq->items[index], &pq->items[smallest]);
    heapify_down(pq, smallest);
  }
}

// Removes an item from the queue
node *dequeue(pqueue *pq) {
  if (!pq->size) {
    printf("Priority queue is empty\n");
    return NULL;
  }

  node *item = pq->items[0];
  pq->items[0] = pq->items[--pq->size];
  heapify_down(pq, 0);
  return item;
}