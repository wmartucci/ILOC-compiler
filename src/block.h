#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

typedef struct block block;
typedef struct blocklist blocklist;

blocklist *new_blocklist(size_t elsize, size_t blksize);
void *balloc(blocklist *bl, bool zerout);
void free_blocklist(blocklist *bl);