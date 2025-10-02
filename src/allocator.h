#include <stdio.h>
#include "operation.h"

#define MIN_REGS 3
#define MAX_REGS 64

/* Runs the renaming algorithm on a given IR. Returns MAXLIVE and encodes numVRs in ->line. */
int rename_registers(record_t *);

/* Allocates physical registers for an ILOC block. */
int allocate_registers(record_t *, int, int, int);

void print_iloc(record_t *, int);