#include "parser.h"
#include "renamer.h"
#include "scheduler.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#define TEST (true)

/* Timing template */
// clock_t start = clock();
// clock_t end = clock();
// printf("Time: %.3f\n", (double)(end - start) / CLOCKS_PER_SEC);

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

  bool dot_flag = false;

  /* ----- Command line parsing ----- */
  while ((c = getopt(argc, argv, "hg")) != -1) {
    switch (c) {

    case 'h':
      print_usage();
      return 0;

    case 'g':
      dot_flag = true;
      break;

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

  // Parse input block
  record_t *block = parse_block(file);
  if (block == NULL) {
    printf("Parse found errors. Terminating.\n");
    return 1;
  }

  // Rename input block
  rename_registers(block);

  // Create dependency graph
  graph *g = compute_dg(block);

  // Compute priorities
  clock_t start = clock();
  compute_prios(g);
  clock_t end = clock();
  if (TEST) {
    printf("Time: %.3f\n", (double)(end - start) / CLOCKS_PER_SEC);
  }

  // Schedule!
  // schedule(g);

  if (dot_flag) {
    make_dotfile(g, filename);
  }

  free_parser();
  free_graph(g);
  fclose(file);

  return 0;
}

void print_usage() {
  printf("Command Syntax:\n");
  printf("        schedule filename [-h]\n\n");
  printf("Required arguments:\n");
  printf("        filename  is the pathname (absolute or relative) to the "
         "input file\n\n");
  printf("Optional flags:\n");
  printf("        -h        print this help message\n");
}