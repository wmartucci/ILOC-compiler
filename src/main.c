#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define ERR_INVALID_WORD(line_num, prefix, c)                                  \
  do {                                                                         \
    fprintf(stderr, "ERROR %d: \"%s%c\" is not a valid word.\n", line_num,     \
            prefix, c);                                                        \
    c = '\n';                                                                  \
  } while (0)
#define ERR_OPCODE_SPACE(line_num, opcode_num, c)                              \
  do {                                                                         \
    printf("ERROR %d: opcode \"%s\" must be followed by whitespace.\n",        \
           line_num, opcodes[opcode_num]);                                     \
    c = '\n';                                                                  \
  } while (0)
#define PRINT_TOKEN(line_num, cat_num, lexeme)                                 \
  (printf("%u: < %s, \"%s\" >\n", line_num, categories[cat_num], lexeme))

// Opcode indices
#define LOAD 0
#define STORE 1
#define LOADI 2
#define ADD 3
#define SUB 4
#define MULT 5
#define LSHIFT 6
#define RSHIFT 7
#define OUTPUT 8
#define NOP 9

// Syntactic category indices
#define C_MEMOP 0
#define C_LOADI 1
#define C_ARITHOP 2
#define C_OUTPUT 3
#define C_NOP 4
#define C_CONSTANT 5
#define C_REGISTER 6
#define C_COMMA 7
#define C_INTO 8
#define C_EOF 9
#define C_EOL 10

// Error state for automaton
#define ERROR 45

void print_usage();
int scan_input(FILE *input);
void parse_input();
void read_input();

// Opcodes
char *opcodes[11] = {"load", "store",  "loadI",  "add",    "sub",
                     "mult", "lshift", "rshift", "output", "nop"};
// Syntactic categories
char *categories[11] = {"MEMOP", "LOADI",    "ARITHOP",  "OUTPUT",
                        "NOP",   "CONSTANT", "REGISTER", "COMMA",
                        "INTO",  "ENDFILE",  "NEWLINE"};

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

  /* ----- Command line parsing ----- */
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
  FILE *input = fopen(input_filename, "r");
  if (input == NULL) {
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

  /* ----- Run appropriate routine ----- */
  if (scan_flag) {
    scan_input(input);
  }

  if (parse_flag) {
  }

  if (read_flag) {
  }

  fclose(input);
  return 0;
}

int scan_input(FILE *input) {
  // Initialize line buffer
  char *line = calloc(1024, sizeof(char));
  if (line == NULL)
    return -1;

  int line_num = 1;

  // Read first line into buffer
  ssize_t nread;
  size_t len = 1024;
  if ((nread = getline(&line, &len, input)) == -1) {
    printf("errno: %d\n", errno);
    PRINT_TOKEN(line_num, C_EOF, "");
    free(line);
    return 0;
  }

  // Append \n to line
  line[nread] = '\n';
  line[nread + 1] = '\0';

  // Set up char iteration vars
  int idx = 0;
  char c = line[idx++];

  // Repeatedly fetch next token
  while (true) {
    // Build lexeme
    switch (c) {
    // Blanks & tabs
    case '\t':
    case ' ':
      c = line[idx++];
      break;

    // "store" & "sub"
    case 's': {
      c = line[idx++];
      if (c == 't') {
        c = line[idx++];
        if (c == 'o') {
          c = line[idx++];
          if (c == 'r') {
            c = line[idx++];
            if (c == 'e') {
              c = line[idx++];
              if (isspace(c)) {
                PRINT_TOKEN(line_num, C_MEMOP, opcodes[STORE]);
              } else {
                ERR_OPCODE_SPACE(line_num, STORE, c);
              }
            } else {
              ERR_INVALID_WORD(line_num, "stor", c);
            }
          } else {
            ERR_INVALID_WORD(line_num, "sto", c);
            break;
          }
        } else {
          ERR_INVALID_WORD(line_num, "st", c);
        }
        // "sub"
      } else if (c == 'u') {
        c = line[idx++];
        if (c == 'b') {
          c = line[idx++];
          if (isspace(c)) {
            PRINT_TOKEN(line_num, C_ARITHOP, opcodes[SUB]);
          } else {
            ERR_OPCODE_SPACE(line_num, SUB, c);
          }
        } else {
          ERR_INVALID_WORD(line_num, "su", c);
        }
      } else {
        ERR_INVALID_WORD(line_num, "s", c);
      }
      break;
    }

    // "\n"
    case '\n': {
      PRINT_TOKEN(line_num, C_EOL, "\\n");

      // Get next line
      if ((nread = getline(&line, &len, input)) == -1) {
        PRINT_TOKEN(line_num, C_EOF, "");
        free(line);
        return 0;
      }

      // Append \n to line
      line[nread] = '\n';
      line[nread + 1] = '\0';

      // Update char iteration vars
      idx = 0;
      c = line[idx++];
      line_num++;
      break;
    }

    default: {
    }
    }
  }

  free(line);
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