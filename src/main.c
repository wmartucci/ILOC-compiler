#include "parser.h"
#include "renamer.h"
#include "scheduler.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define TEST (false)

// Define the opcodes array (declared as extern in operation.h)
char *opcodes[11] = {"load", "store",  "loadI",  "add",    "sub",
                     "mult", "lshift", "rshift", "output", "nop"};

void print_usage();

int main(int argc, char **argv) {
  // Option character
  int c;

  // Current option argv index
  extern int optind;

  // Current option character
  extern int optopt;

  // getopt error message control
  extern int opterr;

  // Suppress getopt error messages
  opterr = 0;

  /* ----- Command line parsing ----- */
  while ((c = getopt(argc, argv, "h")) != -1) {
    switch (c) {

    case 'h':
      print_usage();
      return 0;

    case '?':
      fprintf(stderr, "ERROR: Command line argument '%c' not recognized.\n",
              optopt);
      print_usage();
      return 1;
    }
  }

  // Copy CL argument index so we can increment it
  int argind = optind;

  // Open input file
  char *filename = argv[argind];
  FILE *file = fopen(filename, "r");
  if (file == NULL) {
    fprintf(stderr, "ERROR: Could not open file '%s' as the input file.\n",
            filename);
    print_usage();
    return 1;
  }

  if (TEST) {
  }

  // Parse input block
  record_t *block = parse_block(file);
  if (block == NULL) {
    printf("Parse found errors. Terminating.\n");
    return 1;
  }

  // Rename input block
  rename_registers(block);

  // printf("// MAXLIVE: %d\n", maxlive);
  // print_iloc(block, VIRTUAL);

  graph *g = compute_dg(block);

  free_parser();
  free_graph(g);
  free_scheduler();
  fclose(file);
  return 0;
}

void print_usage() {
  // TODO: implement me
}
