#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

// Scanner's char buffer
char input_buf[1024];

void print_usage();

int main(int argc, char **argv) {
  // Option character
  int c;

  // Current option argv index
  extern int optind;

  // Current option character
  extern int optopt;

  // Suppress getopt error messages
  opterr = 0;

  // Option flags
  bool scan_flag = false;
  bool parse_flag = false;
  bool read_flag = false;

  /* Tracks the number of indicated options. Used to show an error if the user
   includes more than 1. */
  int num_active_opts = 0;

  while ((c = getopt(argc, argv, "hspr")) != -1) {
    switch (c) {
    case 'h':
      print_usage();
      return 0;

    case 's':
      scan_flag = true;
      num_active_opts++;
      break;

    case 'p':
      parse_flag = true;
      num_active_opts++;
      break;

    case 'r':
      read_flag = true;
      num_active_opts++;
      break;

    case '?':
      fprintf(stderr, "ERROR: Command line argument '%c' not recognized.\n",
              optopt);
      print_usage();
      return 1;
    }
  }

  // No arguments remain, meaning user provided no input file.
  if (optind > argc - 1) {
    fprintf(stderr, "ERROR: No input file provided.\n");
    print_usage();
    return 1;
  }

  // User provided more than 1 input file.
  if (optind < argc - 1) {
    fprintf(stderr, "ERROR: Attempt to open more than one input file.\n");
    print_usage();
    return 1;
  }

  // Open input file
  char *input_filename = argv[optind];
  FILE *input_file = fopen(input_filename, "r");
  if (input_file == NULL) {
    fprintf(stderr, "ERROR: Could not open file '%s' as the input file.\n",
            input_filename);
    print_usage();
    return 1;
  }

  // If no options were given, set the parse flag by default.
  if (num_active_opts == 0) {
    parse_flag = true;
  }
  // If more than 1 options was given, select the highest priority set one.
  else if (num_active_opts > 1) {
    fprintf(stderr, "ERROR: Multiple command-line flags found. Try '-h' for "
                    "information on command-line syntax.\n");
    scan_flag = false;
    if (read_flag) {
      parse_flag = false;
    }
  }

  return 0;
}

void print_usage() {
  printf("\nCommand Syntax:\n"
         " ./412fe [flags] filename\n\n"
         "Required arguments:\n"
         "        filename is the pathname (absolute or relative) to the input "
         "file\n\n"
         "Optional flags:\n"
         "        -h       prints this message\n\n"
         "At most one of the following three flags:\n"
         "        -s       prints tokens in token stream\n"
         "        -p       invokes parser and reports on success or failure\n"
         "        -r       prints human readable version of parser's IR\n"
         "If none is specified, the default action is '-p'.\n");
}