#include <stdio.h>
#include "operation.h"

/* Runs the renaming algorithm on a given IR. Returns MAXLIVE and encodes numVRs in ->line. */
int rename_registers(record_t *);

/* Prints a list of ILOC operations given the head of an operation linked list. */
void print_iloc(record_t *, int);