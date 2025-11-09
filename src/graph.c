#include "graph.h"
#include "block.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *edgetypes[3] = {"Data", "Conflict", "Serial"};

int insert_idx = 0;

graph *init_graph(int size) {
  graph *graph = malloc(sizeof(graph) + size * sizeof(node));
  if (graph == NULL) {
    perror("malloc");
    exit(1);
  }

  graph->size = size;

  // Initialize all nodes to zero (sets pointers to NULL)
  memset(graph->nodes, 0, size * sizeof(node));

  return graph;
}

void free_graph(graph *g) {
  for (int i = 0; i < g->size; i++) {
    free(g->nodes[i].targets);
    free(g->nodes[i].parents);
    free(g->nodes[i].edgetypes);
  }

  /* Free nodes */
  free(g);
}

void alloc_edges(node *n, int ct) {
  n->numedges = ct;
  n->targets = malloc(ct * sizeof(int));
  n->edgetypes = malloc(ct * sizeof(edgetype));

  if (!n->targets || !n->edgetypes) {
    perror("malloc");
    exit(1);
  }
}

void alloc_parents(node *n, int ct) {
  n->numparents = ct;
  n->parents = malloc(ct * sizeof(int));

  if (!n->parents) {
    perror("malloc");
    exit(1);
  }
}

void insert_edge(node *src, node *snk, int idx, edgetype type) {
  src->targets[idx] = snk->idx;
  src->edgetypes[idx] = type;
}

node *insert_node(graph *g, record_t *op, int idx) {
  node *n = &g->nodes[insert_idx++];

  n->idx = idx;
  n->op = op;
  n->stat = UNREADY;
  n->prio = 0;

  return n;
}

issue_delay delay(edgetype t) { return t == SERIAL ? ON_ISSUE : ON_RETIRE; }

void fprintop(FILE *file, record_t *op) {
  int s1 = op->operand1.source;
  int r1 = op->operand1.virtual;
  int r2 = op->operand2.virtual;
  int r3 = op->operand3.virtual;

  fprintf(file, "%s ", opcodes[op->opcode]);

  switch (op->opcode) {
  case LOAD:
  case STORE:
    fprintf(file, "r%d => r%d", r1, r3);
    break;
  case LOADI:
    fprintf(file, "%d => r%d", s1, r3);
    break;
  case ADD:
  case SUB:
  case MULT:
  case LSHIFT:
  case RSHIFT:
    fprintf(file, "r%d, r%d => r%d", r1, r2, r3);
    break;
  case OUTPUT:
    fprintf(file, "%d", s1);
    break;
  default:
    break;
  }
}

void make_dotfile(graph *graph, char *filename) {
  // Extract just the filename from the path
  char *base = filename;
  for (char *p = filename; *p != '\0'; p++) {
    if (*p == '/' || *p == '\\') {
      base = p + 1;
    }
  }

  // Remove the .i extension if present
  char basename[256];
  snprintf(basename, sizeof(basename), "%s", base);
  char *dot = strrchr(basename, '.');
  if (dot != NULL) {
    *dot = '\0';
  }

  // Construct output filename in the dot/ directory
  char output_filename[512];
  snprintf(output_filename, sizeof(output_filename),
           "/storage-home/w/wam4/comp412/lab3/dot/_%s.dot", basename);

  FILE *file = fopen(output_filename, "w");
  if (file == NULL) {
    perror("fopen");
    exit(1);
  }

  node n;
  int opnum;

  fprintf(file, "digraph DG {\n");

  // Nodes
  for (int i = 0; i < graph->size; i++) {
    n = graph->nodes[i];
    opnum = n.op->line;

    fprintf(file, "%d [label = \"%d: ", opnum, opnum);
    fprintop(file, n.op);
    fprintf(file, "\nprio: %d", n.prio);
    fprintf(file, "\"];\n");
  }

  // Edges
  edgetype et;
  node *snk;

  for (int i = 0; i < graph->size; i++) {
    n = graph->nodes[i];
    opnum = n.op->line;

    for (int j = 0; j < n.numedges; j++) {
      snk = &graph->nodes[n.targets[j]];

      et = n.edgetypes[j];

      fprintf(file, "%d -> %d [label = \"%s", opnum, snk->op->line,
              edgetypes[et]);
      if (et == DATA) {
        fprintf(file, ", vr%d", snk->op->operand3.virtual);
      }
      fprintf(file, "\"];\n");
    }
  }

  fprintf(file, "}");

  fclose(file);
}









int* compute_descendants(graph *g) {
    int n = g->size;
    int *counts = calloc(n, sizeof(int));
    
    int bitset_words = (n + 63) / 64;
    
    // Single contiguous allocation
    uint64_t *bitset_data = calloc(n * bitset_words, sizeof(uint64_t));
    uint64_t **descendants = malloc(n * sizeof(uint64_t*));
    for (int i = 0; i < n; i++) {
        descendants[i] = bitset_data + i * bitset_words;
    }
    
    // Track the highest word index that has any bits set for each node
    int *max_word = calloc(n, sizeof(int));
    
    for (int i = n - 1; i >= 0; i--) {
        node *curr = &g->nodes[i];
        uint64_t *curr_desc = descendants[i];
        int curr_max = -1;
        
        for (int j = 0; j < curr->numparents; j++) {
            int child = curr->parents[j];
            
            uint64_t *child_desc = descendants[child];
            
            // Add child to descendants
            int child_word = child >> 6;
            curr_desc[child_word] |= (1ULL << (child & 63));
            if (child_word > curr_max) curr_max = child_word;
            
            // Only process up to child's max_word (skip trailing zeros)
            int child_max = max_word[child];
            if (child_max > curr_max) curr_max = child_max;
            
            // Union only non-zero words
            for (int k = 0; k <= child_max; k++) {
                curr_desc[k] |= child_desc[k];
            }
        }
        
        max_word[i] = curr_max;
        
        // Count only up to max_word
        int count = 0;
        for (int k = 0; k <= curr_max; k++) {
            count += __builtin_popcountll(curr_desc[k]);
        }
        counts[i] = count;
    }
    
    free(max_word);
    free(descendants);
    free(bitset_data);
    
    return counts;
}











int* compute_ancestors_OLD(graph *g) {
    int n = g->size;
    int *counts = calloc(n, sizeof(int));
    
    int bitset_words = (n + 63) / 64;
    
    // Single contiguous allocation
    uint64_t *bitset_data = calloc(n * bitset_words, sizeof(uint64_t));
    uint64_t **ancestors = malloc(n * sizeof(uint64_t*));
    for (int i = 0; i < n; i++) {
        ancestors[i] = bitset_data + i * bitset_words;
    }
    
    // Track the relevant word range for each node [min_word, max_word]
    int *min_word = malloc(n * sizeof(int));
    int *max_word = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) {
        min_word[i] = bitset_words;
        max_word[i] = -1;
    }
    
    // Process in reverse topological order
    for (int i = n - 1; i >= 0; i--) {
        node *curr = &g->nodes[i];
        uint64_t *curr_anc = ancestors[i];
        
        if (curr->numparents == 0) continue;
        
        int curr_min = bitset_words;
        int curr_max = -1;
        
        for (int j = 0; j < curr->numparents; j++) {
            int parent = curr->parents[j];
            uint64_t *parent_anc = ancestors[parent];
            
            // Add parent to ancestors
            int parent_word = parent >> 6;
            curr_anc[parent_word] |= (1ULL << (parent & 63));
            
            if (parent_word < curr_min) curr_min = parent_word;
            if (parent_word > curr_max) curr_max = parent_word;
            
            // Union with parent's ancestors (only their active range)
            if (max_word[parent] >= 0) {
                int p_min = min_word[parent];
                int p_max = max_word[parent];
                
                if (p_min < curr_min) curr_min = p_min;
                if (p_max > curr_max) curr_max = p_max;
                
                for (int k = p_min; k <= p_max; k++) {
                    curr_anc[k] |= parent_anc[k];
                }
            }
        }
        
        min_word[i] = curr_min;
        max_word[i] = curr_max;
        
        // Count only in the active range
        int count = 0;
        for (int k = curr_min; k <= curr_max; k++) {
            count += __builtin_popcountll(curr_anc[k]);
        }
        counts[i] = count;
    }
    
    free(min_word);
    free(max_word);
    free(ancestors);
    free(bitset_data);
    
    return counts;
}





int* compute_ancestors_NEW(graph *g) {
    int n = g->size;
    int *counts = calloc(n, sizeof(int));
    
    int bitset_words = (n + 63) / 64;
    
    uint64_t *bitset_data = calloc(n * bitset_words, sizeof(uint64_t));
    uint64_t **ancestors = malloc(n * sizeof(uint64_t*));
    for (int i = 0; i < n; i++) {
        ancestors[i] = bitset_data + i * bitset_words;
    }
    
    int *min_word = malloc(n * sizeof(int));
    int *max_word = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) {
        min_word[i] = bitset_words;
        max_word[i] = -1;
    }
    
    // Process in reverse topological order
    for (int i = n - 1; i >= 0; i--) {
        node *curr = &g->nodes[i];
        
        if (curr->numparents == 0) continue;
        
        uint64_t *curr_anc = ancestors[i];
        
        // Special case: single parent (common case optimization)
        if (curr->numparents == 1) {
            int parent = curr->parents[0];
            uint64_t *parent_anc = ancestors[parent];
            int parent_word = parent >> 6;
            
            // Copy parent's range
            if (max_word[parent] >= 0) {
                int p_min = min_word[parent];
                int p_max = max_word[parent];
                
                memcpy(curr_anc + p_min, parent_anc + p_min, 
                       (p_max - p_min + 1) * sizeof(uint64_t));
                
                min_word[i] = p_min < parent_word ? p_min : parent_word;
                max_word[i] = p_max > parent_word ? p_max : parent_word;
                counts[i] = counts[parent] + 1;
            } else {
                min_word[i] = max_word[i] = parent_word;
                counts[i] = 1;
            }
            
            curr_anc[parent_word] |= (1ULL << (parent & 63));
            continue;
        }
        
        // Multiple parents: find the one with most ancestors and copy it first
        int best_parent = curr->parents[0];
        int best_count = max_word[best_parent] >= 0 ? 
                        (max_word[best_parent] - min_word[best_parent] + 1) : 0;
        
        for (int j = 1; j < curr->numparents; j++) {
            int parent = curr->parents[j];
            int parent_range = max_word[parent] >= 0 ? 
                              (max_word[parent] - min_word[parent] + 1) : 0;
            if (parent_range > best_count) {
                best_parent = parent;
                best_count = parent_range;
            }
        }
        
        // Copy the largest parent's ancestors as a base
        int curr_min = bitset_words;
        int curr_max = -1;
        
        if (max_word[best_parent] >= 0) {
            int p_min = min_word[best_parent];
            int p_max = max_word[best_parent];
            memcpy(curr_anc + p_min, ancestors[best_parent] + p_min,
                   (p_max - p_min + 1) * sizeof(uint64_t));
            curr_min = p_min;
            curr_max = p_max;
        }
        
        // Now merge remaining parents
        for (int j = 0; j < curr->numparents; j++) {
            int parent = curr->parents[j];
            uint64_t *parent_anc = ancestors[parent];
            int parent_word = parent >> 6;
            
            // Add parent bit
            curr_anc[parent_word] |= (1ULL << (parent & 63));
            if (parent_word < curr_min) curr_min = parent_word;
            if (parent_word > curr_max) curr_max = parent_word;
            
            if (parent == best_parent) continue; // Already copied
            
            // Merge this parent's ancestors
            if (max_word[parent] >= 0) {
                int p_min = min_word[parent];
                int p_max = max_word[parent];
                
                if (p_min < curr_min) curr_min = p_min;
                if (p_max > curr_max) curr_max = p_max;
                
                for (int k = p_min; k <= p_max; k++) {
                    curr_anc[k] |= parent_anc[k];
                }
            }
        }
        
        min_word[i] = curr_min;
        max_word[i] = curr_max;
        
        // Count
        int count = 0;
        for (int k = curr_min; k <= curr_max; k++) {
            count += __builtin_popcountll(curr_anc[k]);
        }
        counts[i] = count;
    }
    
    free(min_word);
    free(max_word);
    free(ancestors);
    free(bitset_data);
    
    return counts;
}





int* compute_ancestors(graph *g) {
    int n = g->size;
    int *counts = calloc(n, sizeof(int));
    
    int bitset_words = (n + 63) / 64;
    
    uint64_t *bitset_data = calloc(n * bitset_words, sizeof(uint64_t));
    uint64_t **ancestors = malloc(n * sizeof(uint64_t*));
    for (int i = 0; i < n; i++) {
        ancestors[i] = bitset_data + i * bitset_words;
    }
    
    int *min_word = malloc(n * sizeof(int));
    int *max_word = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) {
        min_word[i] = bitset_words;
        max_word[i] = -1;
    }
    
    // Process in reverse topological order
    for (int i = n - 1; i >= 0; i--) {
        node *curr = &g->nodes[i];
        int numparents = curr->numparents;
        
        if (numparents == 0) continue;
        
        uint64_t *curr_anc = ancestors[i];
        int *parents = curr->parents;
        
        // Single parent fast path
        if (numparents == 1) {
            int parent = parents[0];
            uint64_t *parent_anc = ancestors[parent];
            int parent_word = parent >> 6;
            int parent_bit = parent & 63;
            
            if (max_word[parent] >= 0) {
                int p_min = min_word[parent];
                int p_max = max_word[parent];
                
                // Use memcpy for bulk copy
                memcpy(curr_anc + p_min, parent_anc + p_min, 
                       (p_max - p_min + 1) * sizeof(uint64_t));
                
                curr_anc[parent_word] |= (1ULL << parent_bit);
                
                min_word[i] = (p_min < parent_word) ? p_min : parent_word;
                max_word[i] = (p_max > parent_word) ? p_max : parent_word;
                counts[i] = counts[parent] + 1;
            } else {
                curr_anc[parent_word] = (1ULL << parent_bit);
                min_word[i] = max_word[i] = parent_word;
                counts[i] = 1;
            }
            continue;
        }
        
        // Two parents - special case (also common)
        if (numparents == 2) {
            int p0 = parents[0];
            int p1 = parents[1];
            uint64_t *anc0 = ancestors[p0];
            uint64_t *anc1 = ancestors[p1];
            
            int p0_word = p0 >> 6;
            int p1_word = p1 >> 6;
            
            int curr_min = (p0_word < p1_word) ? p0_word : p1_word;
            int curr_max = (p0_word > p1_word) ? p0_word : p1_word;
            
            if (max_word[p0] >= 0) {
                if (min_word[p0] < curr_min) curr_min = min_word[p0];
                if (max_word[p0] > curr_max) curr_max = max_word[p0];
            }
            if (max_word[p1] >= 0) {
                if (min_word[p1] < curr_min) curr_min = min_word[p1];
                if (max_word[p1] > curr_max) curr_max = max_word[p1];
            }
            
            // Merge both parents in one loop
            for (int k = curr_min; k <= curr_max; k++) {
                curr_anc[k] = anc0[k] | anc1[k];
            }
            
            curr_anc[p0_word] |= (1ULL << (p0 & 63));
            curr_anc[p1_word] |= (1ULL << (p1 & 63));
            
            min_word[i] = curr_min;
            max_word[i] = curr_max;
            
            int count = 0;
            for (int k = curr_min; k <= curr_max; k++) {
                count += __builtin_popcountll(curr_anc[k]);
            }
            counts[i] = count;
            continue;
        }
        
        // Multiple parents (3+): find largest and copy
        int best_parent = parents[0];
        int best_range = max_word[best_parent] >= 0 ? 
                        (max_word[best_parent] - min_word[best_parent]) : -1;
        
        for (int j = 1; j < numparents; j++) {
            int parent = parents[j];
            int parent_range = max_word[parent] >= 0 ? 
                              (max_word[parent] - min_word[parent]) : -1;
            if (parent_range > best_range) {
                best_parent = parent;
                best_range = parent_range;
            }
        }
        
        int curr_min = bitset_words;
        int curr_max = -1;
        
        // Copy largest parent
        if (max_word[best_parent] >= 0) {
            int p_min = min_word[best_parent];
            int p_max = max_word[best_parent];
            memcpy(curr_anc + p_min, ancestors[best_parent] + p_min,
                   (p_max - p_min + 1) * sizeof(uint64_t));
            curr_min = p_min;
            curr_max = p_max;
        }
        
        // Merge remaining parents
        for (int j = 0; j < numparents; j++) {
            int parent = parents[j];
            uint64_t *parent_anc = ancestors[parent];
            int parent_word = parent >> 6;
            
            curr_anc[parent_word] |= (1ULL << (parent & 63));
            if (parent_word < curr_min) curr_min = parent_word;
            if (parent_word > curr_max) curr_max = parent_word;
            
            if (parent == best_parent) continue;
            
            if (max_word[parent] >= 0) {
                int p_min = min_word[parent];
                int p_max = max_word[parent];
                
                if (p_min < curr_min) curr_min = p_min;
                if (p_max > curr_max) curr_max = p_max;
                
                // Unrolled merge
                int k = p_min;
                for (; k + 3 <= p_max; k += 4) {
                    curr_anc[k]   |= parent_anc[k];
                    curr_anc[k+1] |= parent_anc[k+1];
                    curr_anc[k+2] |= parent_anc[k+2];
                    curr_anc[k+3] |= parent_anc[k+3];
                }
                for (; k <= p_max; k++) {
                    curr_anc[k] |= parent_anc[k];
                }
            }
        }
        
        min_word[i] = curr_min;
        max_word[i] = curr_max;
        
        int count = 0;
        for (int k = curr_min; k <= curr_max; k++) {
            count += __builtin_popcountll(curr_anc[k]);
        }
        counts[i] = count;
    }
    
    free(min_word);
    free(max_word);
    free(ancestors);
    free(bitset_data);
    
    return counts;
}