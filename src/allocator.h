#include <stdio.h>
#include "operation.h"

/* Runs the renaming algorithm on a given IR. Returns MAXLIVE. */
int rename_registers(record_t *);
void allocate_registers(FILE *, int);
void print_iloc(record_t *, int);