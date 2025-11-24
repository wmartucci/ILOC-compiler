#include <stdio.h>
#include "operation.h"

/* Returns a CDLL representing the operations in the ILOC block. */
record_t *parse_block(FILE *);

/* Frees the memory associated with the parser's IR. */
void free_parser();

/* Prints the IR of an ILOC block. */
void print_block(record_t *head);