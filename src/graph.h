#include "operation.h"
// TODO: write functions to: create graph, add edges with memory pool management, free graph

#define DELAY(edge_type) (edge_type == SERIAL ? ON_ISSUE : ON_RETIRE)

// Forward declaration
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
    record_t *op;
    edge *succs_head; // dependences
    edge *preds_head; // dependers
    status stat;
} node;

/**
 * Forms part of a LL of a node's edges, hence next_succ and _pred.
 */
struct edge
{
    node *source; // user
    node *target; // definer
    edge *next_succ;
    edge *next_pred;
    edgetype type;
};

node *init_graph(int size);
void free_graph(node graph[]);

void add_edge(node graph[], node *src, node *snk, edgetype type);
