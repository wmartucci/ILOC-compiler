#include "scheduler.h"
#include "block.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

int latencies[10] = {6, 6, 1, 1, 1, 3, 1, 1, 1, 1};

void handle_def(int vr, node *n, node **vr_to_node);
void handle_use(int vr, node *n, node **vr_to_node);
void add_antideps_load(node *n, node *last_store, node **reads_sls,
                       int *reads_end);
void add_antideps_output(node *n, node *last_store, node **last_outputp,
                         node **reads_sls, int *reads_end);
void add_antideps_store(node *n, node **last_storep, node **reads_sls,
                        int *reads_end);

graph *compute_dg(record_t *block) {
  // block->opcode = number of operations
  int opcount = block->opcode;

  // block->line = max VR number
  int numregs = block->line + 1;

  // reads_sls: [node *] = loads/outputs since last store
  node **reads_sls = malloc(opcount * sizeof(node *));

  // acts as the '\0' for reads_sls
  int reads_end = 0;

  node *last_store = NULL;
  node *last_output = NULL;

  // [node *]
  node **vr_to_node = calloc(numregs, sizeof(node *));

  if (!reads_sls || !vr_to_node) {
    perror("malloc/calloc");
    exit(1);
  }

  graph *g = init_graph(opcount);

  int vr1;
  int vr2;
  int vr3;

  int idx = 0;

  for (record_t *op = block->next; op != block; op = op->next) {
    node *n = insert_node(g, op, idx++);

    vr1 = op->operand1.virtual;
    vr2 = op->operand2.virtual;
    vr3 = op->operand3.virtual;

    switch (op->opcode) {
    /* MEMOPS */
    case LOAD:
      // def: 3
      // use: 1
      handle_def(vr3, n, vr_to_node);
      handle_use(vr1, n, vr_to_node);
      add_antideps_load(n, last_store, reads_sls, &reads_end);
      break;
    case OUTPUT:
      add_antideps_output(n, last_store, &last_output, reads_sls, &reads_end);
      break;
    case STORE:
      // use: 1, 3
      handle_use(vr1, n, vr_to_node);
      handle_use(vr3, n, vr_to_node);
      add_antideps_store(n, &last_store, reads_sls, &reads_end);
      break;

    /* OTHER */
    case LOADI:
      // def: 3
      handle_def(vr3, n, vr_to_node);
      break;
    case ADD:
    case SUB:
    case MULT:
    case LSHIFT:
    case RSHIFT:
      // def: 3
      // use: 1, 2
      handle_def(vr3, n, vr_to_node);
      handle_use(vr1, n, vr_to_node);
      if (vr2 != vr1) {
        handle_use(vr2, n, vr_to_node);
      }
      break;
    default:
      break;
    }
  }

  free(reads_sls);
  free(vr_to_node);
  return g;
}










#include <time.h>
#include <string.h>
#define BITS_PER_WORD 64
#define WORD_INDEX(bit) ((bit) >> 6)
#define BIT_OFFSET(bit) ((bit) & 63)

typedef struct {
    uint64_t *words;
    int num_words;
} bitset;

static inline bitset* bitset_create(int n) {
    bitset *bs = malloc(sizeof(bitset));
    bs->num_words = (n + 63) >> 6;
    bs->words = calloc(bs->num_words, sizeof(uint64_t));
    return bs;
}

static inline void bitset_set(bitset *bs, int bit) {
    bs->words[WORD_INDEX(bit)] |= (1ULL << BIT_OFFSET(bit));
}

static inline void bitset_union(bitset *dest, const bitset *src, int num_words) {
    uint64_t *d = dest->words;
    const uint64_t *s = src->words;
    
    // Unroll loop for better performance
    int i = 0;
    for (; i + 3 < num_words; i += 4) {
        d[i] |= s[i];
        d[i+1] |= s[i+1];
        d[i+2] |= s[i+2];
        d[i+3] |= s[i+3];
    }
    for (; i < num_words; i++) {
        d[i] |= s[i];
    }
}

static inline int bitset_count(const bitset *bs) {
    int count = 0;
    for (int i = 0; i < bs->num_words; i++) {
        count += __builtin_popcountll(bs->words[i]);
    }
    return count;
}


int* compute_descendant_counts_optimized(graph *g) {
    int n = g->size;
    int num_words = (n + 63) >> 6;
    
    // Allocate aligned memory for better SIMD access
    uint64_t *all_bits = aligned_alloc(64, n * num_words * sizeof(uint64_t));
    memset(all_bits, 0, n * num_words * sizeof(uint64_t));
    
    bitset *descendants = malloc(n * sizeof(bitset));
    int *counts = malloc(n * sizeof(int));
    
    for (int i = 0; i < n; i++) {
        descendants[i].words = all_bits + (i * num_words);
        descendants[i].num_words = num_words;
    }
    
    // Process in order
    for (int i = 0; i < n; i++) {
        node *cur = &g->nodes[i];
        uint64_t *my_words = descendants[i].words;
        
        for (edge *e = cur->outgoing_head; e != NULL; e = e->next_out) {
            int child_idx = e->target->idx;
            
            // Set bit for child
            my_words[WORD_INDEX(child_idx)] |= (1ULL << BIT_OFFSET(child_idx));
            
            // Prefetch child's bitset
            __builtin_prefetch(descendants[child_idx].words, 0, 3);
            
            // Union operation
            const uint64_t *child_words = descendants[child_idx].words;
            for (int j = 0; j < num_words; j++) {
                my_words[j] |= child_words[j];
            }
        }
        
        // Count using popcount
        int count = 0;
        for (int j = 0; j < num_words; j++) {
            count += __builtin_popcountll(my_words[j]);
        }
        counts[i] = count;
    }
    
    free(all_bits);
    free(descendants);
    
    return counts;
}









void compute_prios(graph *g) {
  clock_t start;
  clock_t end;

  start = clock();
  int *counts = compute_descendant_counts_optimized(g);
  end = clock();
  printf("_optimized: %.3f\n", (double)(end - start) / CLOCKS_PER_SEC);
  for (int i = 0; i < g->size; i++) {
    g->nodes[i].prio = counts[i];
  }
  
}

void handle_def(int vr, node *n, node **vr_to_node) { vr_to_node[vr] = n; }

void handle_use(int vr, node *n, node **vr_to_node) {
  insert_edge(n, vr_to_node[vr], DATA);
}

void add_antideps_load(node *n, node *last_store, node **reads_sls,
                       int *reads_end) {
  if (last_store != NULL) {
    // Conflict edge to most recent store
    insert_edge(n, last_store, CONFLICT);
  }
  reads_sls[(*reads_end)++] = n;
}

void add_antideps_output(node *n, node *last_store, node **last_outputp,
                         node **reads_sls, int *reads_end) {
  if (last_store != NULL) {
    // Conflict edge to most recent store
    insert_edge(n, last_store, CONFLICT);
  }
  reads_sls[(*reads_end)++] = n;

  node *last_output = *last_outputp;
  if (last_output != NULL) {
    // Serialization edge to most recent output
    insert_edge(n, last_output, SERIAL);
  }

  *last_outputp = n;
}

void add_antideps_store(node *n, node **last_storep, node **reads_sls,
                        int *reads_end) {
  node *last_store = *last_storep;

  if (last_store != NULL) {
    // Serialization edge to most recent store
    insert_edge(n, last_store, SERIAL);
  }

  // Serialization edges to all loads & ouputs since last store (or since
  // beginning)
  for (int i = 0; i < *reads_end; i++) {
    node *target = reads_sls[i];
    if (!has_target(n, target)) {
      insert_edge(n, target, SERIAL);
    }
  }

  // Reset reads terminator since we hit a new store
  *reads_end = 0;

  // Update last store value
  *last_storep = n;
}