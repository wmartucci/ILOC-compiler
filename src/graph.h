#ifndef GRAPH_H
#define GRAPH_H

#include "operation.h"
#include <stdbool.h>
#include <stdio.h>

extern int latencies[10];

typedef enum
{
    DATA,
    CONFLICT,
    SERIAL
} edgetype;

/**
 * ON_ISSUE:  can issue once dependence op issues
 * ON_RETIRE: can issue once dependence op retires
 */
typedef enum
{
    ON_ISSUE,
    ON_RETIRE
} issue_delay;

typedef enum
{
    UNREADY,
    READY,
    ACTIVE,
    RETIRED
} status;

typedef struct
{
    int *targets;
    int *parents;
    edgetype *edgetypes;
    edgetype *partypes;
    int numedges;
    int numparents;
    int idx;
    record_t *op;
    status stat;
    int prio;
} node;

typedef struct
{
    int size;
    node nodes[];
} graph;

graph *init_graph(int size);
void free_graph(graph *graph);

node *insert_node(graph *g, record_t *op, int idx);
void insert_edge(node *src, node *snk, int idx, edgetype type);
void alloc_edges(node *n, int ct);
void alloc_parents(node *n, int ct);
issue_delay delay(edgetype t);
void make_dotfile(graph *graph, char *filename);
int* compute_ancestors(graph *g);
int *compute_maxpaths(graph *g);
int *compute_ancestors_dup(graph *g);

void fprintop(FILE *file, record_t *op);

#endif