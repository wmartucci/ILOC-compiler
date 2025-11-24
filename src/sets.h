#ifndef SETS_H
#define SETS_H

#include "graph.h"

/* Encodes a list of nodes, used primarily for the active set. */
typedef struct
{
    node **nodes;
    int size;
    int capacity;
} node_list;

/* Encodes the ready set, dividing operations into sets for each function unit. */
typedef struct
{
    node_list f0_only;
    node_list f1_only;
    node_list unrestricted;
    node_list output;
} ready_set;

/* Initializes a node list. */
void init_node_list(node_list *list, int capacity);

/* Initializes a ready set. */
void init_ready_set(ready_set *ready, int capacity);

/* Frees a node list. */
void free_node_list(node_list *list);

/* Frees a ready set. */
void free_ready_set(ready_set *ready);

/* Adds a node to the appropriate subset of a ready set. */
void ready_add(ready_set *ready, node *n);

/* Checks whether the ready set is empty. */
bool ready_is_empty(ready_set *ready);

/* Returns the highest priority valid operation for functional unit 0. */
node *pop_for_f0(ready_set *ready, bool *output_used);

/* Returns the highest priority valid operation for functional unit 1. */
node *pop_for_f1(ready_set *ready, bool *output_used);

/* Prints the ready set. */
void pready(ready_set *ready);

/* Adds a node to a node list. */
void list_add(node_list *list, node *n, status stat);

/* Checks whether a node list is empty. */
bool list_is_empty(node_list *list);

/* Removes a node from a node list at a given index. */
void list_remove_at(node_list *list, int index);

/* Prints a node list. */
void plist(node_list *list);

#endif