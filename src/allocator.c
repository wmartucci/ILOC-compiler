#include "allocator.h"
#include <stdlib.h>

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

#define RENAME_DEF(operand, sr_vr, lu)                                         \
  {                                                                            \
    RENAME_USE(operand, sr_vr, lu);                                            \
    sr_vr[operand->source] = -1;                                               \
    lu[operand->source] = -1;                                                  \
  }

#define UPDATE_LU(operand, lu, index) (lu[operand.source] = index)

int maxlive, vr;

int rename_registers(record_t *block) {
  maxlive = 0;
  vr = 0;

  // Retrieve specially encoded info from CDLL head.
  int index = block->opcode;
  int maxreg = block->line;

  // Allocate sr_vr – source to virtual register
  int *sr_vr = malloc(maxreg * sizeof(int));
  if (sr_vr == NULL) {
    perror("malloc");
    return -1;
  }

  // Alllocate lu – source register to last use
  int *lu = malloc(maxreg * sizeof(int));
  if (lu == NULL) {
    perror("malloc");
    return -1;
  }

  // Initialize sr_vr and lu
  for (int i = 0; i < maxreg; i++) {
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
    }
    index--;
  }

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