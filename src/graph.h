#include "operation.h"
#include <stdbool.h>

typedef struct edge edge;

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
    int idx;
    record_t *op;
    edge *outgoing_head; // dependences
    edge *incoming_head; // dependers
    status stat;
    int prio;
} node;

/**
 * Forms part of a LL of a node's edges, hence next_out and _in.
 */
struct edge
{
    node *source; // user
    node *target; // definer
    edge *next_out;
    edge *next_in;
    edgetype type;
};

typedef struct
{
    int size;
    node nodes[];
} graph;

graph *init_graph(int size);
void free_graph(graph *graph);

node *insert_node(graph *g, record_t *op, int idx);
void insert_edge(node *src, node *snk, edgetype type);
bool has_target(node *n, node *target);
issue_delay delay(edgetype t);
void make_dotfile(graph *graph, char *filename);