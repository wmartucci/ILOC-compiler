#include "allocator.h"
#include "stack.h"
#include <assert.h>
#include <stdlib.h>

#define WSIZE sizeof(void *)

bool marked[MAX_REGS];
int marked_regs[3];

/* Assigns a virtual register to a use operand. */
#define RENAME_USE(operand, sr_vr, lu)                                         \
  {                                                                            \
    int sr = operand->source;                                                  \
    if (sr_vr[sr] < 0) {                                                       \
      /* No VR --> first use --> new live range */                             \
      if (++numlive > maxlive) {                                               \
        maxlive = numlive;                                                     \
      }                                                                        \
      sr_vr[sr] = vr++;                                                        \
    }                                                                          \
                                                                               \
    operand->virtual = sr_vr[sr];                                              \
    operand->next_use = lu[sr];                                                \
  }

/* Assigns a virtual register to a def operand. */
#define RENAME_DEF(operand, sr_vr, lu)                                         \
  {                                                                            \
    int sr = operand->source;                                                  \
    if (sr_vr[sr] < 0) {                                                       \
      sr_vr[sr] = vr++;                                                        \
    } else {                                                                   \
      /* Has VR --> there's a use below this --> decrement numlive */          \
      numlive--;                                                               \
    }                                                                          \
                                                                               \
    operand->virtual = sr_vr[sr];                                              \
    operand->next_use = lu[sr];                                                \
    sr_vr[operand->source] = -1;                                               \
    lu[operand->source] = -1;                                                  \
  }

/* Updates the last use array. */
#define UPDATE_LU(operand, lu, index) (lu[operand.source] = index)

/* Resets the marked array and the marked_regs index. */
static inline void reset_marked(int *idx);

/* Marks a register as used. */
static inline void mark(int reg, int *idx);

/* Assigns a virtual register to each live range. */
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

  // Encode number of VRs in 'line'
  block->line = vr;
  return maxlive;
}

int allocate_registers(record_t *block, int num_prs, int num_vrs, int maxlive) {
  int spilloc = 32768; // Start address of spill region
  int markidx = 0;     // Index into marked_regs

  // Initialize stack
  stack *s = init_stack(num_prs);

  // Initialize maps
  int *vr_pr = malloc(sizeof(int) * num_vrs);
  int *pr_vr = malloc(sizeof(int) * num_prs);
  int *vr_spilloc = malloc(sizeof(int) * num_vrs);
  int *pr_nu = malloc(sizeof(int) * num_prs);

  if (!vr_pr || !vr_spilloc || !pr_vr || !pr_nu) {
    perror("malloc");
    free(vr_pr);
    free(pr_vr);
    free(vr_spilloc);
    free(pr_nu);
    free(s);
    return -1;
  }

  for (int vr = 0; vr < num_vrs; vr++) {
    vr_pr[vr] = -1;
  }

  for (int pr = 0; pr < num_prs; pr++) {
    pr_vr[pr] = -1;
    pr_nu[pr] = -1;
    push(s, pr);
  }

  // Iterate over block
  for (record_t *op = block->next; op != block; op = op->next) {
    
  }

  free(vr_pr);
  free(pr_vr);
  free(vr_spilloc);
  free(pr_nu);
  free(s);
  return 0;
}

static inline void reset_marked(int *idx) {
  for (int i = 0; i < *idx; i++) {
    marked[marked_regs[i]] = false;
  }
  *idx = 0;
}

static inline void mark(int reg, int *idx) {
  marked[reg] = true;
  marked_regs[(*idx)++] = reg;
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