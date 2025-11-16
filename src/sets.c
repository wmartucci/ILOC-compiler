#include "sets.h"
#include "memwrap.h"
#include <stdio.h>
#include <stdlib.h>

void add_to_list_sorted(node_list *list, node *n);
node *peek(node_list *list);
node *find_best_candidate(node **candidates, int count);
void ready_pop(ready_set *ready, node *n, bool *output_used);
void plist(node_list *list);

void init_node_list(node_list *list, int capacity) {
  list->capacity = capacity;
  list->size = 0;
  list->nodes = Malloc(capacity * sizeof(node *));
}

void init_ready_set(ready_set *ready, int capacity) {
  init_node_list(&ready->f0_only, capacity);
  init_node_list(&ready->f1_only, capacity);
  init_node_list(&ready->output, capacity);
  init_node_list(&ready->unrestricted, capacity);
}

void free_node_list(node_list *list) {
  if (list->nodes != NULL) {
    free(list->nodes);
    list->nodes = NULL;
    list->size = 0;
    list->capacity = 0;
  }
}

void free_ready_set(ready_set *ready) {
  free_node_list(&ready->f0_only);
  free_node_list(&ready->f1_only);
  free_node_list(&ready->output);
  free_node_list(&ready->unrestricted);
}

// Adds a node to the ready set
void ready_add(ready_set *ready, node *n) {
  n->stat = READY;
  switch (n->op->opcode) {
  case LOAD:
  case STORE:
    add_to_list_sorted(&ready->f0_only, n);
    break;
  case MULT:
    add_to_list_sorted(&ready->f1_only, n);
    break;
  case OUTPUT:
    add_to_list_sorted(&ready->output, n);
    break;
  default:
    add_to_list_sorted(&ready->unrestricted, n);
    break;
  }
}

bool ready_is_empty(ready_set *ready) {
  return list_is_empty(&ready->f0_only) && list_is_empty(&ready->f1_only) &&
         list_is_empty(&ready->output) && list_is_empty(&ready->unrestricted);
}

node *pop_for_f0(ready_set *ready, bool *output_used) {
  node *candidates[3] = {NULL, NULL, NULL};

  // Peek at highest priority from each eligible list
  candidates[0] = peek(&ready->f0_only);
  candidates[1] = *output_used ? NULL : peek(&ready->output);
  candidates[2] = peek(&ready->unrestricted);

  // Find the candidate with highest priority
  node *best = find_best_candidate(candidates, 3);

  // Remove the best operation from its list
  if (best != NULL) {
    ready_pop(ready, best, output_used);
  }

  return best;
}

node *pop_for_f1(ready_set *ready, bool *output_used) {
  node *candidates[3] = {NULL, NULL, NULL};

  // Peek at highest priority from each eligible list
  candidates[0] = peek(&ready->f1_only);
  candidates[1] = *output_used ? NULL : peek(&ready->output);
  candidates[2] = peek(&ready->unrestricted);

  // Find the candidate with highest priority
  node *best = find_best_candidate(candidates, 3);

  // Remove the best operation from its list
  if (best != NULL) {
    ready_pop(ready, best, output_used);
  }

  return best;
}

void pready(ready_set *ready) {
  printf("f0: ");
  plist(&ready->f0_only);
  printf("f1: ");
  plist(&ready->f1_only);
  printf("OP: ");
  plist(&ready->output);
  printf("UR: ");
  plist(&ready->unrestricted);
}

void list_add(node_list *list, node *n, status stat) {
  n->stat = stat;
  list->nodes[list->size++] = n;
}

bool list_is_empty(node_list *list) { return list->size <= 0; }

void list_remove_at(node_list *list, int index) {
  // Replace the node at 'index' with the last node, then decrement 'size'
  list->nodes[index] = list->nodes[--list->size];
}

void plist(node_list *list) {
  printf("[");
  for (int i = 0; i < list->size; i++) {
    node *n = list->nodes[i];
    printf("(%d, %d)", n->op->line, n->prio);

    if (i < list->size - 1) {
      printf(", ");
    }
  }
  printf("]\n");
}

// Returns the highest priority (first) node in a list
node *peek(node_list *list) {
  if (list->size <= 0) {
    return NULL;
  }
  return list->nodes[0];
}

node *remove_top(node_list *list) {
  if (list->size == 0)
    return NULL;
  node *n = list->nodes[0];
  // Shift remaining elements left
  for (int i = 0; i < list->size - 1; i++) {
    list->nodes[i] = list->nodes[i + 1];
  }
  list->size--;
  return n;
}

void add_to_list_sorted(node_list *list, node *n) {
  if (list->size >= list->capacity) {
    fprintf(stderr, "Error: Ready list overflow\n");
    exit(1);
  }
  int i = list->size - 1;
  while (i >= 0 && list->nodes[i]->prio < n->prio) {
    list->nodes[i + 1] = list->nodes[i];
    i--;
  }
  list->nodes[i + 1] = n;
  list->size++;
}

node *find_best_candidate(node **candidates, int count) {
  node *best = NULL;
  for (int i = 0; i < count; i++) {
    node *cand = candidates[i];
    if (cand != NULL) {
      if (best == NULL || cand->prio > best->prio) {
        best = cand;
      }
    }
  }
  return best;
}

void ready_pop(ready_set *ready, node *n, bool *output_used) {
  switch (n->op->opcode) {
  case LOAD:
  case STORE:
    remove_top(&ready->f0_only);
    break;
  case MULT:
    remove_top(&ready->f1_only);
    break;
  case OUTPUT:
    remove_top(&ready->output);
    *output_used = true;
    break;
  default:
    remove_top(&ready->unrestricted);
    break;
  }
}