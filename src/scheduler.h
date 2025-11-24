#include "graph.h"

/* Creates a dependence graph from a sequence of ILOC operations. */
graph *compute_dg(record_t *block);

/* Updates each node's 'prio' field with a priority. */
void compute_prios(graph *g);

/* Schedules ILOC operations based on a dependence graph. */
void schedule(graph *g);