#ifndef OPERATION_H
#define OPERATION_H

// Opcode constants
#define LOAD 0
#define STORE 1
#define LOADI 2
#define ADD 3
#define SUB 4
#define MULT 5
#define LSHIFT 6
#define RSHIFT 7
#define OUTPUT 8
#define NOP 9

// Register types
#define SOURCE 0
#define VIRTUAL 1
#define PHYSICAL 2

extern char *opcodes[11];

/* Op record CDLL */
typedef struct operand
{
    int source;
    int virtual;
    int physical;
    int next_use;
} operand_t;

/* An internal representation record of an ILOC operation. */
typedef struct record
{
    struct record *next; // Next record
    struct record *prev; // Previous record

    int line;   // Line number.   *** ENCODES max_reg IN HEAD ***
    int opcode; // Opcode number. *** ENCODES opcount IN HEAD ***

    operand_t operand1;
    operand_t operand2;
    operand_t operand3;
} record_t;

// record_t *newop();
// void free_scheduler();
// void insert_op_before(record_t *new, record_t *successor);
// void remove_op(record_t *op);

#endif /* OPERATION_H */