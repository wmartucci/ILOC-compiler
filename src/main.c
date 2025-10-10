#include "allocator.h"
#include "parser.h"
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

  bool rename_flag = false;

  /* ----- Command line parsing ----- */
  while ((c = getopt(argc, argv, "hx")) != -1) {
    switch (c) {

    case 'h':
      print_usage();
      return 0;

    case 'x':
      rename_flag = true;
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

  // Number of registers
  int num_prs;

  // Look for register number
  if (!rename_flag) {
    num_prs = atoi(argv[argind]);

    if (num_prs < MIN_REGS || num_prs > MAX_REGS) {
      fprintf(stderr,
              "ERROR: register number must be between 3 and 64 (given %d)\n",
              num_prs);
      return 1;
    }

    argind++;
  }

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

  record_t *block = parse_block(file);
  if (block == NULL) {
    printf("Parse found errors. Terminating.\n");
    return 1;
  }

  int maxlive = rename_registers(block);

  if (rename_flag) {
    printf("// MAXLIVE: %d\n", maxlive);
    print_iloc(block, VIRTUAL);
  } else {
    int num_vrs = block->line;
    if (allocate_registers(block, num_prs, num_vrs, maxlive) < 0) {
      fprintf(stderr, "Allocation error\n");
      return 1;
    }
    print_iloc(block, PHYSICAL);
  }

  /* free_parser frees the pools created during parsing. freepools frees the
   * record pools created by allocator during spills and restores. It's not
   * great, I know; but, it's too dangerous to go back and edit the parser now
   */
  free_parser();
  free_allocator();
  fclose(file);
  return 0;
}

void print_usage() {
  printf("Command Syntax:\n");
  printf("    412alloc k filename [-h]\n\n");
  printf("Required arguments:\n");
  printf("    k        specifies the number of registers available to the "
         "allocator\n");
  printf("    filename is the pathname (absolute or relative) to the input "
         "file\n\n");
  printf("Optional flags:\n");
  printf("    -x       only performs renaming\n");
  printf("    -h       prints this message\n");
}
