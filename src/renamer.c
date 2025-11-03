#include "renamer.h"
#include <assert.h>
#include <stdlib.h>

/* Updates the last use array. */
#define UPDATE_LU(operand, lu, index) (lu[operand.source] = index)

static inline void rename_use(operand_t *operand, int *sr_vr, int *lu,
                              int *numlive, int *maxlive, int *vr);

static inline void rename_def(operand_t *operand, int *sr_vr, int *lu,
                              int *numlive, int *maxlive, int *vr);

int rename_registers(record_t *block) {
  int numlive = 0;
  int maxlive = 0;
  int vr = 0;

  // Retrieve specially encoded info from CDLL head.
  int index = block->opcode;     // ->opcode = opcount
  int numregs = block->line + 1; // ->line   = max register number

  // Allocate sr_vr – source to virtual register
  int *sr_vr = malloc(numregs * sizeof(int));
  if (sr_vr == NULL) {
    perror("malloc");
    return -1;
  }

  // Alllocate lu – source register to last use
  int *lu = malloc(numregs * sizeof(int));
  if (lu == NULL) {
    free(sr_vr);
    perror("malloc");
    return -1;
  }

  // Initialize sr_vr and lu
  for (int i = 0; i < numregs; i++) {
    sr_vr[i] = -1;
    lu[i] = -1;
  }

  // Traverse the block bottom-up
  for (record_t *op = block->prev; op != block; op = op->prev) {
    // Change line value to be opnum
    // op->line = index;

    // Assign a virtual register to each live range
    switch (op->opcode) {
    case LOAD:
      rename_def((&op->operand3), sr_vr, lu, &numlive, &maxlive, &vr);
      rename_use((&op->operand1), sr_vr, lu, &numlive, &maxlive, &vr);
      UPDATE_LU((op->operand1), lu, index);
      break;
    case LOADI:
      rename_def((&op->operand3), sr_vr, lu, &numlive, &maxlive, &vr);
      break;
    case STORE:
      rename_use((&op->operand1), sr_vr, lu, &numlive, &maxlive, &vr);
      rename_use((&op->operand3), sr_vr, lu, &numlive, &maxlive, &vr);
      UPDATE_LU((op->operand1), lu, index);
      UPDATE_LU((op->operand3), lu, index);
      break;
    case ADD:
    case SUB:
    case MULT:
    case LSHIFT:
    case RSHIFT:
      rename_def((&op->operand3), sr_vr, lu, &numlive, &maxlive, &vr);
      rename_use((&op->operand1), sr_vr, lu, &numlive, &maxlive, &vr);
      rename_use((&op->operand2), sr_vr, lu, &numlive, &maxlive, &vr);
      UPDATE_LU((op->operand1), lu, index);
      UPDATE_LU((op->operand2), lu, index);
      break;
    default:
      break;
    }
    index--;
  }

  free(sr_vr);
  free(lu);

  // Encode number of VRs in 'line'
  block->line = vr;
  return maxlive;
}

void print_iloc(record_t *block, int regtype) {
  assert(regtype >= SOURCE && regtype <= PHYSICAL);

  int r1, r2, r3;

  for (record_t *op = block->next; op != block; op = op->next) {
    // Choose which register type in the IR to print.
    switch (regtype) {
    case SOURCE:
      r1 = op->operand1.source;
      r2 = op->operand2.source;
      r3 = op->operand3.source;
      break;
    case VIRTUAL:
      r1 = op->operand1.virtual;
      r2 = op->operand2.virtual;
      r3 = op->operand3.virtual;
      break;
    case PHYSICAL:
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

static inline void rename_use(operand_t *operand, int *sr_vr, int *lu,
                              int *numlive, int *maxlive, int *vr) {
  int sr = operand->source;

  // First use we've seen --> end of "new" live range
  if (sr_vr[sr] < 0) {
    if (++(*numlive) > *maxlive) {
      *maxlive = *numlive;
    }
    sr_vr[sr] = (*vr)++;
  }

  operand->virtual = sr_vr[sr];
  operand->next_use = lu[sr];
}

static inline void rename_def(operand_t *operand, int *sr_vr, int *lu,
                              int *numlive, int *maxlive, int *vr) {
  int sr = operand->source;
  // Has no use below it
  if (sr_vr[sr] < 0) {
    sr_vr[sr] = (*vr)++;

    if (*numlive == *maxlive) {
      (*maxlive)++;
    }
  } else {
    // Has a use below it --> start of a live range --> decrement numlive
    (*numlive)--;
  }

  operand->virtual = sr_vr[sr];
  operand->next_use = lu[sr];
  sr_vr[operand->source] = -1;
  lu[operand->source] = -1;
}