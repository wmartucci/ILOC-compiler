#ifndef SETS_H
#define SETS_H

#include "graph.h"

typedef struct {
    node **nodes;
    int size;
    int capacity;
} node_list;

typedef struct {
    node_list f0_only;
    node_list f1_only;
    node_list unrestricted;
    node_list output;
} ready_set;

bool isempty(node_list *list);
bool ready_isempty(ready_set *ready);
node *select_for_f0(ready_set *ready, bool *output_used);
node *select_for_f1(ready_set *ready, bool *output_used);

#endif