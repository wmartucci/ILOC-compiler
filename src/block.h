#include <stdint.h>
#include <stdlib.h>

typedef struct block block;
typedef struct blocklist blocklist;

blocklist *new_blocklist(size_t el_size);
void *balloc(blocklist *bl);
void free_blocklist(blocklist *bl);