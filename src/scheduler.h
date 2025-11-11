#include "graph.h"

graph *compute_dg(record_t *block);
void compute_prios(graph *g);
void schedule(graph *g);