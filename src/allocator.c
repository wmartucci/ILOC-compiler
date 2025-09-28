#include "allocator.h"
#include <stdlib.h>

/* Assigns a virtual register to a use operand. */
#define RENAME_USE(operand, sr_vr, lu)                                         \
  {                                                                            \
    int sr = operand->source;                                                  \
    if (sr_vr[sr] < 0) {                                                       \
      sr_vr[sr] = vr++;                                                        \
    }                                                                          \
                                                                               \
    operand->virtual = sr_vr[sr];                                              \
    operand->next_use = lu[sr];                                                \
  }

/* Assigns a virtual register to a def operand. */
#define RENAME_DEF(operand, sr_vr, lu)                                         \
  {                                                                            \
    RENAME_USE(operand, sr_vr, lu);                                            \
    sr_vr[operand->source] = -1;                                               \
    lu[operand->source] = -1;                                                  \
  }

/* Updates the last use array. */
#define UPDATE_LU(operand, lu, index) (lu[operand.source] = index)

int maxlive, vr;

/* Assigns a virtual register to each live range. */
int rename_registers(record_t *block) {
  // TODO: calculate maxlive
  maxlive = 0;
  vr = 0;

  // Retrieve specially encoded info from CDLL head.
  int index = block->opcode;
  int maxreg = block->line;

  // Allocate sr_vr – source to virtual register
  int *sr_vr = malloc((maxreg + 1) * sizeof(int));
  if (sr_vr == NULL) {
    perror("malloc");
    return -1;
  }

  // Alllocate lu – source register to last use
  int *lu = malloc((maxreg + 1) * sizeof(int));
  if (lu == NULL) {
    perror("malloc");
    return -1;
  }

  // Initialize sr_vr and lu
  for (int i = 0; i < maxreg + 1; i++) {
    sr_vr[i] = -1;
    lu[i] = -1;
  }

  // Traverse the block bottom-up
  for (record_t *op = block->prev; op != block; op = op->prev) {
    // Assign a virtual register to each live range
    switch (op->opcode) {
    case LOAD:
      RENAME_DEF((&op->operand3), sr_vr, lu);
      RENAME_USE((&op->operand1), sr_vr, lu);
      UPDATE_LU((op->operand1), lu, index);
      UPDATE_LU((op->operand3), lu, index);
      break;
    case LOADI:
      RENAME_DEF((&op->operand3), sr_vr, lu);
      UPDATE_LU((op->operand3), lu, index);
      break;
    case STORE:
      RENAME_USE((&op->operand1), sr_vr, lu);
      RENAME_USE((&op->operand3), sr_vr, lu);
      UPDATE_LU((op->operand1), lu, index);
      UPDATE_LU((op->operand3), lu, index);
      break;
    case ADD:
    case SUB:
    case MULT:
    case LSHIFT:
    case RSHIFT:
      RENAME_DEF((&op->operand3), sr_vr, lu);
      RENAME_USE((&op->operand1), sr_vr, lu);
      RENAME_USE((&op->operand2), sr_vr, lu);
      UPDATE_LU((op->operand1), lu, index);
      UPDATE_LU((op->operand2), lu, index);
      UPDATE_LU((op->operand3), lu, index);
      break;
    default:
      break;
    }
    index--;
  }

  free(sr_vr);
  free(lu);
  return maxlive;
}

void rename_use(operand_t *operand, int *sr_vr, int *lu) {
  int sr = operand->source;
  if (sr_vr[sr] < 0) {
    sr_vr[sr] = vr++;
  }

  operand->virtual = sr_vr[sr];
  operand->next_use = lu[sr];
}

void rename_def(operand_t *operand, int *sr_vr, int *lu) {
  rename_use(operand, sr_vr, lu);
  sr_vr[operand->source] = -1;
  lu[operand->source] = -1;
}

void print_iloc(record_t *block, int reg) {
  if (reg < 0 || reg > 2) {
    printf("print_iloc: reg out of range\n");
    return;
  }

  int r1, r2, r3;

  for (record_t *op = block->next; op != block; op = op->next) {
    switch (reg) {
    case 0:
      r1 = op->operand1.source;
      r2 = op->operand2.source;
      r3 = op->operand3.source;
      break;
    case 1:
      r1 = op->operand1.virtual;
      r2 = op->operand2.virtual;
      r3 = op->operand3.virtual;
      break;
    case 2:
      r1 = op->operand1.physical;
      r2 = op->operand2.physical;
      r3 = op->operand3.physical;
      break;
    }

    int s1 = op->operand1.source;

    printf("%s ", opcodes[op->opcode]);

    switch (op->opcode) {
    case LOAD:
    case STORE:
      printf("r%d => r%d", r1, r3);
      break;
    case LOADI:
      printf("%d => r%d", s1, r3);
      break;
    case ADD:
    case SUB:
    case MULT:
    case LSHIFT:
    case RSHIFT:
      printf("r%d, r%d => r%d", r1, r2, r3);
      break;
    case OUTPUT:
      printf("%d", s1);
      break;
    default:
      break;
    }
    printf("\n");
  }
}