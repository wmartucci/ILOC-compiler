#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>


/* Represents a contiguous block of memory. Used to reduce malloc calls. */
typedef struct block block;

/* A linked list node of memory blocks. */
typedef struct blocklist blocklist;

/* Creates a new memory block list. */
blocklist *new_blocklist(size_t elsize, size_t blksize);

/* Returns a pointer the next available slot in the current memory block. */
void *balloc(blocklist *bl, bool zerout);

/* Frees a memory block list. */
void free_blocklist(blocklist *bl);