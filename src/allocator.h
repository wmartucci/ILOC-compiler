#include <stdio.h>
#include "operation.h"

/* Runs the renaming algorithm on a given IR. Returns MAXLIVE and encodes numVRs in ->line. */
int rename_registers(record_t *);
int allocate_registers(record_t *, int, int, int);
void print_iloc(record_t *, int);