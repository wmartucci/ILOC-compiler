#include "allocator.h"
#include "stack.h"
#include <assert.h>
#include <stdlib.h>

#define WSIZE sizeof(void *)

bool marked[MAX_REGS]; // Bit vector of marked PRs
int marked_regs[3];    // Marked registers in current allocator iteration
int spilloc = 32768;   // Start address of spill region
int spillreg;          // Reserved register for spill addresses
stack *s;              // Register stack

// Allocator algorithm bookkeeping maps
int *vr_pr;
int *pr_vr;
int *vr_spilloc;
int *pr_nu;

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

/* "Allocates" a physical register, spilling if necessary. */
static inline int get_pr(int vr, int nu, int num_prs);

/* Returns the unmarked physical register with the greatest NU value. */
static inline int get_vic_reg(int num_prs);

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
  // Check if we'll need to spill at some point
  if (maxlive > num_prs) {
    spillreg = num_prs - 1;
    // Adjust num_prs to exclude the spill register
    num_prs--;
  }

  int markidx = 0; // Index into marked_regs

  // Initialize stack
  s = init_stack(num_prs);

  // Initialize maps
  vr_pr = malloc(sizeof(int) * num_vrs);
  pr_vr = malloc(sizeof(int) * num_prs);
  vr_spilloc = malloc(sizeof(int) * num_vrs);
  pr_nu = malloc(sizeof(int) * num_prs);

  if (!vr_pr || !vr_spilloc || !pr_vr || !pr_nu) {
    perror("malloc");
    exit(1);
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
    reset_marked(&markidx);
  }

  free(vr_pr);
  free(pr_vr);
  free(vr_spilloc);
  free(pr_nu);
  free(s);
  return 0;
}

static inline int get_pr(int vr, int nu, int num_prs) {
  int pr;
  if (!isEmpty(s)) {
    pr = pop(s);
  } else {
    pr = get_vic_reg(num_prs);
    assert(pr >= 0);

    // TODO: implement this function!
    spill(pr);
  }

  // Update maps for new PR
  vr_pr[vr] = pr;
  pr_vr[pr] = vr;
  pr_nu[pr] = nu;
}

static inline int get_vic_reg(int num_prs) {
  int vic_reg = -1;
  int max_nu = -1;

  for (int pr = 0; pr < num_prs; pr++) {
    // Find unmarked PR with highest NU
    int nu = pr_nu[pr];
    if (nu > max_nu && !marked[pr]) {
      max_nu = nu;
      vic_reg = pr;
    }
  }

  return vic_reg;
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

static inline void insert_op_before(record_t *new, record_t *successor) {
  new->next = successor;
  new->prev = successor->prev;
  successor->prev->next = new;
  successor->prev = new;
}