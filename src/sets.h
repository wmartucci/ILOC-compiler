#ifndef SETS_H
#define SETS_H

#include <stdio.h>
#include "graph.h"

typedef struct {
    node **nodes;
    size_t size;
    size_t capacity;
} node_list;

typedef struct {
    node_list f0_only;
    node_list f1_only;
    node_list unrestricted;
    node_list output;
} ready_set;

void ready_add(ready_set *ready, node *n);
node *select_for_f0(ready_set *ready, bool *output_used);
node *select_for_f1(ready_set *ready, bool *output_used);

#endif