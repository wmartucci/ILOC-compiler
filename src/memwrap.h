#ifndef MEMWRAP_H
#define MEMWRAP_H

#include <stdlib.h>

/* A wrapper for malloc. Handles failure by exiting. */
void *Malloc(size_t size);

/* A wrapper for calloc. Handles failure by exiting. */
void *Calloc(size_t nmemb, size_t size);

#endif