#include "allocator.h"
#include "stack.h"
#include <assert.h>
#include <stdlib.h>

#define DEBUG (false)
#define WSIZE (sizeof(void *))

int spilloc = 32768; // Start address of spill region
int spillreg = -1;   // Reserved register for spill addresses
stack *s;            // Register stack
int marked_reg = -1;

int num_vrs;
int num_prs;

// Allocator algorithm bookkeeping maps
int *vr_pr;      // VR to PR
int *pr_vr;      // PR to VR
int *vr_spilloc; // VR to spill location
int *pr_nu;      // PR to next use
int *vr_remat;   // VR to rematerialization value

// Used to debug
int opnum = 0;

/* Updates the last use array. */
#define UPDATE_LU(operand, lu, index) (lu[operand.source] = index)

static inline void rename_use(operand_t *operand, int *sr_vr, int *lu,
                              int *numlive, int *maxlive, int *vr);

static inline void rename_def(operand_t *operand, int *sr_vr, int *lu,
                              int *numlive, int *maxlive, int *vr);

/* Allocates a use register. */
static inline void alloc_use(record_t *op, operand_t *operand);

/* "Allocates" a physical register, spilling if necessary. */
static inline int get_pr(int vr, int nu, record_t *op);

/* Stores a physical register in ILOC memory and inserts operations to perform
 * it. */
static inline void spill(int pr, record_t *op);

/* Restores a vr's value to its pr. */
static inline void restore(int vr, int pr, record_t *op);

/* Checks if an operand has a last use register, freeing it if so. */
static inline void checkfree_lu(operand_t *operand);

/* Allocates a def register. */
static inline void alloc_def(record_t *op, operand_t *operand);

/* Returns the unmarked physical register with the greatest NU value. */
static inline int get_vic_reg();

static inline void insert_op_before(record_t *new, record_t *successor);

static inline void checkmaps();

static inline void checknu();

void pm();

void ps();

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

int allocate_registers(record_t *block, int pr_ct, int vr_ct, int maxlive) {
  num_vrs = vr_ct;
  num_prs = pr_ct;

  // Check if we'll need to spill at some point
  if (maxlive > num_prs) {
    spillreg = --num_prs;
  }

  // Initialize stack
  s = init_stack(num_prs);

  // Initialize maps
  vr_pr = malloc(sizeof(int) * num_vrs);
  pr_vr = malloc(sizeof(int) * num_prs);
  vr_spilloc = malloc(sizeof(int) * num_vrs);
  pr_nu = malloc(sizeof(int) * num_prs);
  vr_remat = malloc(sizeof(int) * num_vrs);

  if (!vr_pr || !vr_spilloc || !pr_vr || !pr_nu || !vr_remat) {
    perror("malloc");
    exit(1);
  }

  for (int vr = 0; vr < num_vrs; vr++) {
    vr_pr[vr] = -1;
    vr_remat[vr] = -1;
  }

  for (int pr = 0; pr < num_prs; pr++) {
    pr_vr[pr] = -1;
    pr_nu[pr] = -1;
    push(s, pr);
  }

  operand_t *oper1;
  operand_t *oper2;
  operand_t *oper3;

  // Iterate over block
  for (record_t *op = block->next; op != block; op = op->next) {
    opnum++;

    marked_reg = -1;
    oper1 = &op->operand1;
    oper2 = &op->operand2;
    oper3 = &op->operand3;

    switch (op->opcode) {
    case LOAD:
      // uses: 1
      // def: 3
      alloc_use(op, oper1);
      checkfree_lu(oper1);
      alloc_def(op, oper3);
      break;
    case LOADI:
      // def: 3
      alloc_def(op, oper3);
      break;
    case STORE:
      // uses: 1, 3
      alloc_use(op, oper1);
      alloc_use(op, oper3);
      checkfree_lu(oper1);
      checkfree_lu(oper3);
      break;
    case ADD:
    case SUB:
    case MULT:
    case LSHIFT:
    case RSHIFT:
      // uses: 1, 2
      // def: 3
      alloc_use(op, oper1);
      alloc_use(op, oper2);
      checkfree_lu(oper1);
      checkfree_lu(oper2);
      alloc_def(op, oper3);
      break;
    default:
      break;
    }

    if (DEBUG) {
      checkmaps();
      checknu();
    }
  }

  free(vr_pr);
  free(pr_vr);
  free(vr_spilloc);
  free(pr_nu);
  free(vr_remat);
  free(s);
  return 0;
}

static inline void alloc_use(record_t *op, operand_t *operand) {
  int vr = operand->virtual;
  int pr = vr_pr[vr];

  // vr isn't in a pr, so get a pr for it
  if (pr < 0) {
    pr = get_pr(vr, operand->next_use, op);
    // Check if vr was previously spilled
    if (vr_spilloc[vr] >= 0 || vr_remat[vr] != -1) {
      restore(vr, pr, op);
    }
  }

  // Update next use
  pr_nu[pr] = operand->next_use;

  // Update operand's pr field
  operand->physical = pr;

  marked_reg = marked_reg < 0 ? operand->physical : marked_reg;
}

static inline int get_pr(int vr, int nu, record_t *op) {
  int pr;
  if (!isEmpty(s)) {
    pr = pop(s);
  } else {
    pr = get_vic_reg();
    assert(pr >= 0);
    spill(pr, op);
  }

  // Update maps for new PR
  vr_pr[vr] = pr;
  pr_vr[pr] = vr;
  pr_nu[pr] = nu;

  return pr;
}

static inline int get_vic_reg() {
  int vic_reg_all = -1;
  int max_nu_all = -1;

  int vic_reg_remat = -1;
  int max_nu_remat = -1;

  for (int pr = 0; pr < num_prs; pr++) {
    if (pr == marked_reg) {
      continue;
    }
    
    // PR with max NU
    int nu = pr_nu[pr];
    if (nu >= max_nu_all) {
      max_nu_all = nu;
      vic_reg_all = pr;
    }

    // Rematerializable PR with max NU
    if (vr_remat[pr_vr[pr]] != -1 && nu > max_nu_remat) {
      max_nu_remat = nu;
      vic_reg_remat = pr;
    }
  }

  if (vic_reg_remat != -1) {
    if (max_nu_remat >= max_nu_all - 6) {
      return vic_reg_remat;
    }
  }

  return vic_reg_all;
}

static inline void spill(int pr, record_t *op) {
  // Get and free PR's current VR
  int vr = pr_vr[pr];
  vr_pr[vr] = -1;

  // Value is rematerializable --> just free
  if (vr_remat[vr] != -1) {
    return;
  }

  vr_spilloc[vr] = spilloc;

  // Insert: loadI {spill location} => {spill register}
  record_t *loadI = getrecord();
  loadI->opcode = LOADI;
  loadI->operand1.source = spilloc;
  loadI->operand3.physical = spillreg;
  insert_op_before(loadI, op);

  spilloc += WSIZE;

  // Insert: store {victim register} => {spill register}
  record_t *store = getrecord();
  store->opcode = STORE;
  store->operand1.physical = pr;
  store->operand3.physical = spillreg;
  insert_op_before(store, op);
}

static inline void restore(int vr, int pr, record_t *op) {
  /* Rematerialization restore */
  if (vr_remat[vr] != -1) {
    record_t *loadI = getrecord();
    loadI->opcode = LOADI;
    loadI->operand1.source = vr_remat[vr];
    loadI->operand3.physical = pr;
    insert_op_before(loadI, op);

    return;
  }

  /* Traditional restore */
  // Put vr's spilloc in spill register
  record_t *loadI = getrecord();
  loadI->opcode = LOADI;
  loadI->operand1.source = vr_spilloc[vr];
  loadI->operand3.physical = spillreg;
  insert_op_before(loadI, op);

  record_t *load = getrecord();
  load->opcode = LOAD;
  load->operand1.physical = spillreg;
  load->operand3.physical = pr;
  insert_op_before(load, op);

  vr_spilloc[vr] = -1;
}

static inline void checkfree_lu(operand_t *operand) {
  int pr = operand->physical;
  if (operand->next_use == -1 && pr_vr[pr] != -1) {
    // printf("// FREE vr%d pr%d\n", pr_vr[pr], pr);
    vr_pr[pr_vr[pr]] = -1;
    pr_vr[pr] = -1;
    pr_nu[pr] = -1;
    push(s, pr);
  }
}

static inline void alloc_def(record_t *op, operand_t *operand) {
  marked_reg = -1;
  int vr = operand->virtual;

  int pr = get_pr(vr, operand->next_use, op);
  operand->physical = pr;

  // Clear old rematerialization value
  vr_remat[vr] = -1;

  // Def has no uses --> give its pr back
  if (operand->next_use == -1) {
    vr_pr[pr_vr[pr]] = -1;
    pr_vr[pr] = -1;
    pr_nu[pr] = -1;
    push(s, pr);
    return;
  }

  // Mark loadI as rematerializable
  if (op->opcode == LOADI) {
    vr_remat[vr] = op->operand1.source;
  }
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

static inline void checkmaps() {
  // Iterate over prs
  for (int i = 0; i < num_prs; i++) {
    if (pr_vr[i] != -1 && vr_pr[pr_vr[i]] != i) {
      fprintf(stderr, "pr_vr[%d] = %d, but vr_pr[%d] = %d\n", i, pr_vr[i],
              pr_vr[i], vr_pr[pr_vr[i]]);
    }
  }

  // Iterate over vrs
  for (int vr = 0; vr < num_vrs; vr++) {
    if (vr_pr[vr] != -1 && pr_vr[vr_pr[vr]] != vr) {
      fprintf(stderr, "vr_pr[%d] = %d, but pr_vr[%d] = %d\n", vr, vr_pr[vr],
              vr_pr[vr], pr_vr[vr_pr[vr]]);
    }
  }
}

static inline void checknu() {
  for (int pr = 0; pr < num_prs; pr++) {
    int nu = pr_nu[pr];
    if (nu != -1 && nu <= opnum) {
      fprintf(stderr, "pr%d's NU = %d which is <= %d\n", pr, nu, opnum);
    }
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

/**
 * Debugging functions
 */
void pm() {
  printf("--- VR to PR ---\n");
  for (int vr = 0; vr < num_vrs; vr++) {
    int pr = vr_pr[vr];
    if (pr < 0) {
      printf("%d: -\n", vr);
    } else {
      printf("%d: %d\n", vr, pr);
    }
  }

  printf("--- PR to VR ---\n");
  for (int pr = 0; pr < num_prs; pr++) {
    int vr = pr_vr[pr];
    if (vr < 0) {
      printf("%d: -\n", pr);
    } else {
      printf("%d: %d\n", pr, vr);
    }
  }

  printf("--- PR to NU ---\n");
  for (int pr = 0; pr < num_prs; pr++) {
    int nu = pr_nu[pr];
    if (nu < 0) {
      printf("%d: -\n", pr);
    } else {
      printf("%d: %d\n", pr, nu);
    }
  }

  printf("--- VR to Remat ---\n");
  for (int vr = 0; vr < num_vrs; vr++) {
    int rem = vr_remat[vr];
    if (rem < 0) {
      printf("%d: -\n", vr);
    } else {
      printf("%d: %d\n", vr, rem);
    }
  }
}

void ps() { print_stack(s); }