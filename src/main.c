#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define NEXT_CHAR(c, line, idx) (c = line[idx++])
#define ERR_INVALID_WORD(line_num, prefix, c)                                  \
  do {                                                                         \
    fprintf(stderr, "ERROR %d: \"%s%c\" is not a valid word.\n", line_num,     \
            prefix, c == '\n' ? ' ' : c);                                      \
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
#define PRINT_CONSTANT(line_num, n)                                            \
  (printf("%u: < %s, \"%d\" >\n", line_num, categories[C_CONSTANT], n))
#define PRINT_REGISTER(line_num, n)                                            \
  (printf("%u: < %s, \"r%d\" >\n", line_num, categories[C_REGISTER], n))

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

// Other token indices
#define INTO 0
#define COMMA 1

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

void print_usage();
int scan_input(FILE *input);
void parse_input();
void read_input();

// Opcodes
char *opcodes[11] = {"load", "store",  "loadI",  "add",    "sub",
                     "mult", "lshift", "rshift", "output", "nop"};

// Other tokens
char *alt_tokens[2] = {"=>", ","};

// Syntactic categories
char *categories[11] = {"MEMOP", "LOADI",   "ARITHOP", "OUTPUT",
                        "NOP",   "CONST",   "REG",     "COMMA",
                        "INTO",  "ENDFILE", "NEWLINE"};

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
  bool newline_flag = false;

  // Repeatedly fetch next token
  while (true) {
    // Fetch next line if previous character was a newline
    if (newline_flag) {
      newline_flag = false;
      line_num++;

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
      NEXT_CHAR(c, line, idx);
    }

    // Build lexeme
    switch (c) {
    /* Whitespace */
    case '\t':
    case '\r':
    case ' ':
      NEXT_CHAR(c, line, idx);
      break;

    /* "store", "sub" */
    case 's': {
      NEXT_CHAR(c, line, idx);
      // "store"
      if (c == 't') {
        NEXT_CHAR(c, line, idx);
        if (c == 'o') {
          NEXT_CHAR(c, line, idx);
          if (c == 'r') {
            NEXT_CHAR(c, line, idx);
            if (c == 'e') {
              NEXT_CHAR(c, line, idx);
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
        NEXT_CHAR(c, line, idx);
        if (c == 'b') {
          NEXT_CHAR(c, line, idx);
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

    /* "load", "loadI", "lshift" */
    case 'l': {
      NEXT_CHAR(c, line, idx);
      if (c == 'o') {
        NEXT_CHAR(c, line, idx);
        if (c == 'a') {
          NEXT_CHAR(c, line, idx);
          if (c == 'd') {
            NEXT_CHAR(c, line, idx);
            // "loadI"
            if (c == 'I') {
              NEXT_CHAR(c, line, idx);
              if (isspace(c)) {
                PRINT_TOKEN(line_num, C_LOADI, opcodes[LOADI]);
              } else {
                ERR_OPCODE_SPACE(line_num, LOADI, c);
              }
              // "load"
            } else if (isspace(c)) {
              PRINT_TOKEN(line_num, C_MEMOP, opcodes[LOAD]);
            } else {
              ERR_INVALID_WORD(line_num, "load", c);
            }
          } else {
            ERR_INVALID_WORD(line_num, "loa", c);
          }
        } else {
          ERR_INVALID_WORD(line_num, "lo", c);
        }
        // "lshift"
      } else if (c == 's') {
        NEXT_CHAR(c, line, idx);
        if (c == 'h') {
          NEXT_CHAR(c, line, idx);
          if (c == 'i') {
            NEXT_CHAR(c, line, idx);
            if (c == 'f') {
              NEXT_CHAR(c, line, idx);
              if (c == 't') {
                NEXT_CHAR(c, line, idx);
                if (isspace(c)) {
                  PRINT_TOKEN(line_num, C_ARITHOP, opcodes[LSHIFT]);
                } else {
                  ERR_OPCODE_SPACE(line_num, LSHIFT, c);
                }
              } else {
                ERR_INVALID_WORD(line_num, "lshif", c);
              }
            } else {
              ERR_INVALID_WORD(line_num, "lshi", c);
            }
          } else {
            ERR_INVALID_WORD(line_num, "lsh", c);
          }
        } else {
          ERR_INVALID_WORD(line_num, "ls", c);
        }
      } else {
        ERR_INVALID_WORD(line_num, "l", c);
      }
      break;
    }

    /* "rshift", register */
    case 'r': {
      NEXT_CHAR(c, line, idx);
      // "rshift"
      if (c == 's') {
        NEXT_CHAR(c, line, idx);
        if (c == 'h') {
          NEXT_CHAR(c, line, idx);
          if (c == 'i') {
            NEXT_CHAR(c, line, idx);
            if (c == 'f') {
              NEXT_CHAR(c, line, idx);
              if (c == 't') {
                NEXT_CHAR(c, line, idx);
                if (isspace(c)) {
                  PRINT_TOKEN(line_num, C_ARITHOP, opcodes[RSHIFT]);
                } else {
                  ERR_OPCODE_SPACE(line_num, RSHIFT, c);
                }
              } else {
                ERR_INVALID_WORD(line_num, "rshif", c);
              }
            } else {
              ERR_INVALID_WORD(line_num, "rshi", c);
            }
          } else {
            ERR_INVALID_WORD(line_num, "rsh", c);
          }
        } else {
          ERR_INVALID_WORD(line_num, "rs", c);
        }
        // Register
      } else if (c >= '0' && c <= '9') {
        int n = (int)(c - '0');
        NEXT_CHAR(c, line, idx);
        while (c >= '0' && c <= '9') {
          n = (10 * n) + (int)(c - '0');
          NEXT_CHAR(c, line, idx);
        }
        PRINT_REGISTER(line_num, n);
      } else {
        ERR_INVALID_WORD(line_num, "r", c);
      }
      break;
    }

    /* "mult" */
    case 'm': {
      NEXT_CHAR(c, line, idx);
      if (c == 'u') {
        NEXT_CHAR(c, line, idx);
        if (c == 'l') {
          NEXT_CHAR(c, line, idx);
          if (c == 't') {
            NEXT_CHAR(c, line, idx);
            if (isspace(c)) {
              PRINT_TOKEN(line_num, C_ARITHOP, opcodes[MULT]);
            } else {
              ERR_OPCODE_SPACE(line_num, MULT, c);
            }
          } else {
            ERR_INVALID_WORD(line_num, "mul", c);
          }
        } else {
          ERR_INVALID_WORD(line_num, "mu", c);
        }
      } else {
        ERR_INVALID_WORD(line_num, "m", c);
      }
      break;
    }

    /* "add" */
    case 'a': {
      NEXT_CHAR(c, line, idx);
      if (c == 'd') {
        NEXT_CHAR(c, line, idx);
        if (c == 'd') {
          NEXT_CHAR(c, line, idx);
          if (isspace(c)) {
            PRINT_TOKEN(line_num, C_ARITHOP, opcodes[ADD]);
          } else {
            ERR_OPCODE_SPACE(line_num, ADD, c);
          }
        } else {
          ERR_INVALID_WORD(line_num, "ad", c);
        }
      } else {
        ERR_INVALID_WORD(line_num, "a", c);
      }
      break;
    }

    /* "nop" */
    case 'n': {
      NEXT_CHAR(c, line, idx);
      if (c == 'o') {
        NEXT_CHAR(c, line, idx);
        if (c == 'p') {
          NEXT_CHAR(c, line, idx);
          if (isspace(c)) {
            PRINT_TOKEN(line_num, C_NOP, opcodes[NOP]);
          } else {
            ERR_OPCODE_SPACE(line_num, NOP, c);
          }
        } else {
          ERR_INVALID_WORD(line_num, "no", c);
        }
      } else {
        ERR_INVALID_WORD(line_num, "n", c);
      }
      break;
    }

    /* "output" */
    case 'o': {
      NEXT_CHAR(c, line, idx);
      if (c == 'u') {
        NEXT_CHAR(c, line, idx);
        if (c == 't') {
          NEXT_CHAR(c, line, idx);
          if (c == 'p') {
            NEXT_CHAR(c, line, idx);
            if (c == 'u') {
              NEXT_CHAR(c, line, idx);
              if (c == 't') {
                NEXT_CHAR(c, line, idx);
                if (isspace(c)) {
                  PRINT_TOKEN(line_num, C_OUTPUT, opcodes[OUTPUT]);
                } else {
                  ERR_OPCODE_SPACE(line_num, OUTPUT, c);
                }
              } else {
                ERR_INVALID_WORD(line_num, "outpu", c);
              }
            } else {
              ERR_INVALID_WORD(line_num, "outp", c);
            }
          } else {
            ERR_INVALID_WORD(line_num, "out", c);
          }
        } else {
          ERR_INVALID_WORD(line_num, "ou", c);
        }
      } else {
        ERR_INVALID_WORD(line_num, "o", c);
      }
      break;
    }

    /* "=>" */
    case '=': {
      NEXT_CHAR(c, line, idx);
      if (c == '>') {
        NEXT_CHAR(c, line, idx);
        // Not an opcode -> no whitespace required
        PRINT_TOKEN(line_num, C_INTO, alt_tokens[INTO]);
      } else {
        ERR_INVALID_WORD(line_num, "=", c);
      }
      break;
    }

    /* "," */
    case ',':
      NEXT_CHAR(c, line, idx);
      PRINT_TOKEN(line_num, C_COMMA, alt_tokens[COMMA]);
      break;

    /* "//" */
    // NOTE: "\n" must directly follow this case
    case '/': {
      NEXT_CHAR(c, line, idx);
      if (c == '/') {
        c = '\n';
        [[fallthrough]];
      } else {
        ERR_INVALID_WORD(line_num, "/", c);
        break;
      }
    }

    /* "\n" */
    case '\n': {
      PRINT_TOKEN(line_num, C_EOL, "\\n");
      newline_flag = true;
      break;
    }

    default: {
      /* Constants */
      if (c >= '0' && c <= '9') {
        int n = (int)(c - '0');
        NEXT_CHAR(c, line, idx);
        while (c >= '0' && c <= '9') {
          n = (10 * n) + (int)(c - '0');
          NEXT_CHAR(c, line, idx);
        }
        PRINT_CONSTANT(line_num, n);
      } else {
        ERR_INVALID_WORD(line_num, "", c);
      }
      break;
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