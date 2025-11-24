#include "block.h"
#include <stdio.h>

struct block {
  void *start;
  uintptr_t end;
  struct block *next;
};

struct blocklist {
  block *head;
  block *curblock;
  void *curp;
  size_t elsize;
  size_t blksize;
};

blocklist *new_blocklist(size_t elsize, size_t blksize) {
  blocklist *bl = malloc(sizeof(blocklist));

  if (bl == NULL) {
    perror("malloc");
    exit(1);
  }

  bl->head = NULL;
  bl->curblock = NULL;
  bl->curp = NULL;
  bl->elsize = elsize;
  bl->blksize = blksize;

  return bl;
}


/* Creates a new memory block. */
void new_block(blocklist *bl, bool zerout) {
  size_t blksize = bl->blksize * bl->elsize;

  // Alloc block struct
  block *new = malloc(sizeof(block));
  if (new == NULL) {
    perror("malloc");
    exit(1);
  }

  if (bl->head == NULL) {
    bl->head = new;
  } else {
    bl->curblock->next = new;
  }

  bl->curblock = new;

  // Alloc memory for edges
  if (zerout) {
    bl->curblock->start = calloc(bl->blksize, bl->elsize);
  } else {
    bl->curblock->start = malloc(blksize);
  }

  if (bl->curblock->start == NULL) {
    perror("malloc");
    exit(1);
  }
  bl->curblock->end = (uintptr_t)bl->curblock->start + blksize;
  bl->curblock->next = NULL;

  bl->curp = bl->curblock->start;
}

void *balloc(blocklist *bl, bool zerout) {
  if (bl->head == NULL || (uintptr_t)bl->curp >= bl->curblock->end) {
    new_block(bl, zerout);
  }
  void *result = bl->curp;
  bl->curp = (void *)((char *)bl->curp + bl->elsize);
  return result;
}

void free_blocklist(blocklist *bl) {
  if (bl->head == NULL) {
    free(bl);
    return;
  }

  block *cur = bl->head;
  block *next;

  while (cur != NULL) {
    next = cur->next;
    free(cur->start);
    free(cur);
    cur = next;
  }

  free(bl);
}