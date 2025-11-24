#include "memwrap.h"
#include <stdio.h>

void *Malloc(size_t size) {
  void *p = malloc(size);
  if (!p) {
    perror("malloc");
    exit(1);
  }
  return p;
}

void *Calloc(size_t nmemb, size_t size) {
  void *p = calloc(nmemb, size);
  if (!p) {
    perror("calloc");
    exit(1);
  }
  return p;
}
