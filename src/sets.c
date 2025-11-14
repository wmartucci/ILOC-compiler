#include "sets.h"
#include <stdio.h>
#include <stdlib.h>

bool isempty(node_list *list) { return list->size <= 0; }

bool ready_isempty(ready_set *ready) {
  return isempty(&ready->f0_only) && isempty(&ready->f1_only) &&
         isempty(&ready->output) && isempty(&ready->unrestricted);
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

// Adds a node to the ready set
void ready_add(ready_set *ready, node *n) {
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

node *select_for_f0(ready_set *ready, bool *output_used) {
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

node *select_for_f1(ready_set *ready, bool *output_used) {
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