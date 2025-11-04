#include "operation.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

// #define SIZE 2000
// #define POOLSIZE (SIZE * sizeof(record_t))

// typedef struct pool {
//   record_t *start;
//   uintptr_t end;
//   struct pool *next;
// } pool;

// pool *head = NULL;
// pool *current_pool;
// record_t *recp;

// void insert_op_before(record_t *new, record_t *successor) {
//   new->next = successor;
//   new->prev = successor->prev;
//   successor->prev->next = new;
//   successor->prev = new;
// }

// void remove_op(record_t *op) {
//   op->prev->next = op->next;
//   op->next->prev = op->prev;
// }

// void addpool() {
//   // Alloc pool struct
//   pool *new = malloc(sizeof(pool));
//   if (new == NULL) {
//     perror("malloc");
//     exit(1);
//   }

//   if (head == NULL) {
//     head = new;
//   } else {
//     current_pool->next = new;
//   }

//   current_pool = new;

//   // Alloc records region
//   current_pool->start = malloc(POOLSIZE);
//   if (current_pool->start == NULL) {
//     perror("malloc");
//     exit(1);
//   }
//   current_pool->end = (uintptr_t)current_pool->start + POOLSIZE;
//   current_pool->next = NULL;

//   recp = current_pool->start;
// }

// record_t *newop() {
//   if (head == NULL || (uintptr_t)recp >= current_pool->end) {
//     addpool();
//   }
//   return recp++;
// }

// void free_scheduler() {
//   if (head == NULL) {
//     return;
//   }

//   pool *cur = head;
//   pool *next;

//   while (cur != NULL) {
//     next = cur->next;
//     free(cur->start);
//     free(cur);
//     cur = next;
//   }
// }