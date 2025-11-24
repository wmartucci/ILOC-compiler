#ifndef GRAPH_H
#define GRAPH_H

#include "operation.h"
#include <stdbool.h>
#include <stdio.h>

// Maps each opcode to its cycle latency.
extern int latencies[10];

/**
 * Describes the kinds of dependences one operation can have on another.
 * - DATA: a data dependency edge.
 * - CONFLICT: a conflict dependency edge.
 * - SERIAL: a serial dependency edge.
 */
typedef enum
{
    DATA,
    CONFLICT,
    SERIAL
} edgetype;

/**
 * Describes the set of issue delays an operation can have.
 * - ON_ISSUE:  can issue once dependence op issues
 * - ON_RETIRE: can issue once dependence op retires
 */
typedef enum
{
    ON_ISSUE,
    ON_RETIRE
} issue_delay;

/**
 * Describes the set of scheduling statuses an operation can have.
 * - UNREADY: The operation is not ready for scheduling.
 * - READY: The operation is ready for scheduling.
 * - ACTIVE: The operation is currently executing.
 * - RETIRED: The operation has finished executing.
 */
typedef enum
{
    UNREADY,
    READY,
    ACTIVE,
    RETIRED
} status;

/* Describes a node in an ILOC dependence graph. */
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

/* Describes a dependency graph. */
typedef struct
{
    int size;
    node nodes[];
} graph;

/* Initializes a dependence graph. */
graph *init_graph(int size);

/* Frees a dependence graph */
void free_graph(graph *graph);

/* Inserts a new node into a dependence graph at an index. */
node *insert_node(graph *g, record_t *op, int idx);

/* Inserts an edge between 2 nodes. */
void insert_edge(node *src, node *snk, int idx, edgetype type);

/* Allocates a specific number of edges leaving a node. */
void alloc_edges(node *n, int ct);

/* Allocates a specific number of edges entering a node. */
void alloc_parents(node *n, int ct);

/* Returns the issue time dictated by an edge type. */
issue_delay delay(edgetype t);

/* Converts a dependence graph to Graphviz format. */
void make_dotfile(graph *graph, char *filename);

/* Computes the maximum latency-weighted path to a root for each node. */
int *compute_maxpaths(graph *g);

/* Prints an operation to a stream. */
void fprintop(FILE *file, record_t *op);

#endif