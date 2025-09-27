#include <stdio.h>
#include "operation.h"

// /* Op record CDLL */
// typedef struct operand {
//   int source;
//   int virtual;
//   int physical;
//   int next_use;
// } operand_t;

// /* An internal representation record of an ILOC operation. */
// typedef struct record {
//   struct record *next; // Next record
//   struct record *prev; // Previous record

//   int line;   // Line number.   *** ENCODES max_reg IN HEAD ***
//   int opcode; // Opcode number. *** ENCODES opcount IN HEAD ***

//   operand_t operand1;
//   operand_t operand2;
//   operand_t operand3;
// } record_t;

/* Returns a CDLL representing the operations in the ILOC block. */
record_t *parse_block(FILE *);

/* Frees the memory associated with the parser's IR. */
void free_parser();

/* Prints the IR of an ILOC block. */
void print_block(record_t *head);