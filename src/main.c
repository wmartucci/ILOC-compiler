#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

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

int main(int argc, char **argv) {
  // Option character
  int c;

  // Option variables
  extern int optind;
  extern int optopt;
  // Suppress getopt error messages
  opterr = 0;

  // Option flags
  //   bool scan_flag = false;
  //   bool parse_flag = false;
  //   bool read_flag = false;

  // /* Tracks the number of indicated options. Used to show an error if the user
  //  includes more than 1. */
  //   int num_active_opts = 0;

  while ((c = getopt(argc, argv, "hspr")) != -1) {
    switch (c) {
    case 'h':
      print_usage();
      break;

    // case 's':
    //   scan_flag = true;
    //   num_active_opts++;
      
    // case 'p':
    //   parse_flag = true;
    //   num_active_opts++;

    // case 'r':
    //   read_flag = true;
    //   num_active_opts++;

    case '?':
      fprintf(stderr, "ERROR: Command line argument '%c' not recognized.\n", optopt);
      print_usage();
    }
  }

  return 0;
}