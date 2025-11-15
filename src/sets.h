#ifndef SETS_H
#define SETS_H

#include "graph.h"

typedef struct
{
    node **nodes;
    int size;
    int capacity;
} node_list;

typedef struct
{
    node_list f0_only;
    node_list f1_only;
    node_list unrestricted;
    node_list output;
} ready_set;

void init_node_list(node_list *list, int capacity);
void init_ready_set(ready_set *ready, int capacity);

void free_node_list(node_list *list);
void free_ready_set(ready_set *ready);

void ready_add(ready_set *ready, node *n);
bool ready_is_empty(ready_set *ready);
node *pop_for_f0(ready_set *ready, bool *output_used);
node *pop_for_f1(ready_set *ready, bool *output_used);
void pready(ready_set *ready);

void list_add(node_list *list, node *n, status stat);
bool list_is_empty(node_list *list);
void list_remove_at(node_list *list, int index);
void plist(node_list *list);

#endif