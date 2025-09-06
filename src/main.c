#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/* Macros */
#define NEXT_CHAR(c, line, idx) (c = line[idx++])

#define SET_TOKEN(cat, opc, cons)                                              \
  {                                                                            \
    token.category = cat;                                                      \
    token.opcode = opc;                                                        \
    token.constant = cons;                                                     \
  }

#define ERR_INVALID_WORD(line_num, prefix, c)                                  \
  {                                                                            \
    fprintf(stderr, "ERROR %d: \"%s%c\" is not a valid word.\n", line_num,     \
            prefix, c == '\n' ? ' ' : c);                                      \
    c = '\n';                                                                  \
    token.category = ERROR;                                                    \
    error_flag = true;                                                         \
  }

#define ERR_OPCODE_SPACE(line_num, opcode_num, c)                              \
  {                                                                            \
    fprintf(stderr,                                                            \
            "ERROR %d: opcode \"%s\" must be followed by whitespace.\n",       \
            line_num, opcodes[opcode_num]);                                    \
    c = '\n';                                                                  \
    token.category = ERROR;                                                    \
    error_flag = true;                                                         \
  }

#define PRINT_TOKEN()                                                          \
  {                                                                            \
    printf("%d: < %s, ", line_num, categories[token.category]);                \
    if (token.category >= 0 && token.category <= 4) {                          \
      printf("\"%s\"", opcodes[token.opcode]);                                 \
    } else if (token.category >= 7 && token.category <= 10) {                  \
      printf("\"%s\"", alt_lexemes[token.category - 7]);                       \
    } else {                                                                   \
      /* If here, it's a register or constant */                               \
      printf("\"");                                                            \
      if (token.category == C_REGISTER) {                                      \
        printf("r");                                                           \
      }                                                                        \
      printf("%d\"", token.constant);                                          \
    }                                                                          \
    printf(" >\n");                                                            \
  }

#define NEXT_TOKEN()                                                           \
  {                                                                            \
    /* Fetch next line if previous character was a newline */                  \
    if (newline_flag) {                                                        \
      newline_flag = false;                                                    \
      line_num++;                                                              \
                                                                               \
      /* Get next line */                                                      \
      if ((nread = getline(&line, &len, input)) == -1) {                       \
        SET_TOKEN(C_EOF, -1, -1);                                              \
        continue;                                                              \
      }                                                                        \
                                                                               \
      /* Append \n to line */                                                  \
      line[nread] = '\n';                                                      \
      line[nread + 1] = '\0';                                                  \
                                                                               \
      /* Update char iteration vars */                                         \
      idx = 0;                                                                 \
      NEXT_CHAR(c, line, idx);                                                 \
    }                                                                          \
    /* Skip whitespace */                                                      \
    while (c == '\t' || c == '\r' || c == ' ') {                               \
      NEXT_CHAR(c, line, idx);                                                 \
    }                                                                          \
                                                                               \
    /* Build lexeme */                                                         \
    switch (c) {                                                               \
    /* Whitespace */                                                           \
    case '\t':                                                                 \
    case '\r':                                                                 \
    case ' ':                                                                  \
      NEXT_CHAR(c, line, idx);                                                 \
      continue;                                                                \
                                                                               \
    /* "store", "sub" */                                                       \
    case 's': {                                                                \
      NEXT_CHAR(c, line, idx);                                                 \
      /* "store" */                                                            \
      if (c == 't') {                                                          \
        NEXT_CHAR(c, line, idx);                                               \
        if (c == 'o') {                                                        \
          NEXT_CHAR(c, line, idx);                                             \
          if (c == 'r') {                                                      \
            NEXT_CHAR(c, line, idx);                                           \
            if (c == 'e') {                                                    \
              NEXT_CHAR(c, line, idx);                                         \
              if (isspace(c)) {                                                \
                SET_TOKEN(C_MEMOP, STORE, -1);                                 \
              } else {                                                         \
                ERR_OPCODE_SPACE(line_num, STORE, c);                          \
              }                                                                \
            } else {                                                           \
              ERR_INVALID_WORD(line_num, "stor", c);                           \
            }                                                                  \
          } else {                                                             \
            ERR_INVALID_WORD(line_num, "sto", c);                              \
          }                                                                    \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "st", c);                                 \
        }                                                                      \
        /* "sub" */                                                            \
      } else if (c == 'u') {                                                   \
        NEXT_CHAR(c, line, idx);                                               \
        if (c == 'b') {                                                        \
          NEXT_CHAR(c, line, idx);                                             \
          if (isspace(c)) {                                                    \
            SET_TOKEN(C_ARITHOP, SUB, -1);                                     \
          } else {                                                             \
            ERR_OPCODE_SPACE(line_num, SUB, c);                                \
          }                                                                    \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "su", c);                                 \
        }                                                                      \
      } else {                                                                 \
        ERR_INVALID_WORD(line_num, "s", c);                                    \
      }                                                                        \
      break;                                                                   \
    }                                                                          \
                                                                               \
    /* "load", "loadI", "lshift" */                                            \
    case 'l': {                                                                \
      NEXT_CHAR(c, line, idx);                                                 \
      if (c == 'o') {                                                          \
        NEXT_CHAR(c, line, idx);                                               \
        if (c == 'a') {                                                        \
          NEXT_CHAR(c, line, idx);                                             \
          if (c == 'd') {                                                      \
            NEXT_CHAR(c, line, idx);                                           \
            /* "loadI" */                                                      \
            if (c == 'I') {                                                    \
              NEXT_CHAR(c, line, idx);                                         \
              if (isspace(c)) {                                                \
                SET_TOKEN(C_LOADI, LOADI, -1);                                 \
              } else {                                                         \
                ERR_OPCODE_SPACE(line_num, LOADI, c);                          \
              }                                                                \
              /* "load" */                                                     \
            } else if (isspace(c)) {                                           \
              SET_TOKEN(C_MEMOP, LOAD, -1);                                    \
            } else {                                                           \
              ERR_INVALID_WORD(line_num, "load", c);                           \
            }                                                                  \
          } else {                                                             \
            ERR_INVALID_WORD(line_num, "loa", c);                              \
          }                                                                    \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "lo", c);                                 \
        }                                                                      \
        /* "lshift" */                                                         \
      } else if (c == 's') {                                                   \
        NEXT_CHAR(c, line, idx);                                               \
        if (c == 'h') {                                                        \
          NEXT_CHAR(c, line, idx);                                             \
          if (c == 'i') {                                                      \
            NEXT_CHAR(c, line, idx);                                           \
            if (c == 'f') {                                                    \
              NEXT_CHAR(c, line, idx);                                         \
              if (c == 't') {                                                  \
                NEXT_CHAR(c, line, idx);                                       \
                if (isspace(c)) {                                              \
                  SET_TOKEN(C_ARITHOP, LSHIFT, -1);                            \
                } else {                                                       \
                  ERR_OPCODE_SPACE(line_num, LSHIFT, c);                       \
                }                                                              \
              } else {                                                         \
                ERR_INVALID_WORD(line_num, "lshif", c);                        \
              }                                                                \
            } else {                                                           \
              ERR_INVALID_WORD(line_num, "lshi", c);                           \
            }                                                                  \
          } else {                                                             \
            ERR_INVALID_WORD(line_num, "lsh", c);                              \
          }                                                                    \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "ls", c);                                 \
        }                                                                      \
      } else {                                                                 \
        ERR_INVALID_WORD(line_num, "l", c);                                    \
      }                                                                        \
      break;                                                                   \
    }                                                                          \
                                                                               \
    /* "rshift", register */                                                   \
    case 'r': {                                                                \
      NEXT_CHAR(c, line, idx);                                                 \
      /* "rshift" */                                                           \
      if (c == 's') {                                                          \
        NEXT_CHAR(c, line, idx);                                               \
        if (c == 'h') {                                                        \
          NEXT_CHAR(c, line, idx);                                             \
          if (c == 'i') {                                                      \
            NEXT_CHAR(c, line, idx);                                           \
            if (c == 'f') {                                                    \
              NEXT_CHAR(c, line, idx);                                         \
              if (c == 't') {                                                  \
                NEXT_CHAR(c, line, idx);                                       \
                if (isspace(c)) {                                              \
                  SET_TOKEN(C_ARITHOP, RSHIFT, -1);                            \
                } else {                                                       \
                  ERR_OPCODE_SPACE(line_num, RSHIFT, c);                       \
                }                                                              \
              } else {                                                         \
                ERR_INVALID_WORD(line_num, "rshif", c);                        \
              }                                                                \
            } else {                                                           \
              ERR_INVALID_WORD(line_num, "rshi", c);                           \
            }                                                                  \
          } else {                                                             \
            ERR_INVALID_WORD(line_num, "rsh", c);                              \
          }                                                                    \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "rs", c);                                 \
        }                                                                      \
        /* Register */                                                         \
      } else if (c >= '0' && c <= '9') {                                       \
        int n = (int)(c - '0');                                                \
        NEXT_CHAR(c, line, idx);                                               \
        while (c >= '0' && c <= '9') {                                         \
          n = (10 * n) + (int)(c - '0');                                       \
          NEXT_CHAR(c, line, idx);                                             \
        }                                                                      \
        SET_TOKEN(C_REGISTER, -1, n);                                          \
      } else {                                                                 \
        ERR_INVALID_WORD(line_num, "r", c);                                    \
      }                                                                        \
      break;                                                                   \
    }                                                                          \
                                                                               \
    /* "mult" */                                                               \
    case 'm': {                                                                \
      NEXT_CHAR(c, line, idx);                                                 \
      if (c == 'u') {                                                          \
        NEXT_CHAR(c, line, idx);                                               \
        if (c == 'l') {                                                        \
          NEXT_CHAR(c, line, idx);                                             \
          if (c == 't') {                                                      \
            NEXT_CHAR(c, line, idx);                                           \
            if (isspace(c)) {                                                  \
              SET_TOKEN(C_ARITHOP, MULT, -1);                                  \
            } else {                                                           \
              ERR_OPCODE_SPACE(line_num, MULT, c);                             \
            }                                                                  \
          } else {                                                             \
            ERR_INVALID_WORD(line_num, "mul", c);                              \
          }                                                                    \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "mu", c);                                 \
        }                                                                      \
      } else {                                                                 \
        ERR_INVALID_WORD(line_num, "m", c);                                    \
      }                                                                        \
      break;                                                                   \
    }                                                                          \
                                                                               \
    /* "add" */                                                                \
    case 'a': {                                                                \
      NEXT_CHAR(c, line, idx);                                                 \
      if (c == 'd') {                                                          \
        NEXT_CHAR(c, line, idx);                                               \
        if (c == 'd') {                                                        \
          NEXT_CHAR(c, line, idx);                                             \
          if (isspace(c)) {                                                    \
            SET_TOKEN(C_ARITHOP, ADD, -1);                                     \
          } else {                                                             \
            ERR_OPCODE_SPACE(line_num, ADD, c);                                \
          }                                                                    \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "ad", c);                                 \
        }                                                                      \
      } else {                                                                 \
        ERR_INVALID_WORD(line_num, "a", c);                                    \
      }                                                                        \
      break;                                                                   \
    }                                                                          \
                                                                               \
    /* "nop" */                                                                \
    case 'n': {                                                                \
      NEXT_CHAR(c, line, idx);                                                 \
      if (c == 'o') {                                                          \
        NEXT_CHAR(c, line, idx);                                               \
        if (c == 'p') {                                                        \
          NEXT_CHAR(c, line, idx);                                             \
          if (isspace(c)) {                                                    \
            SET_TOKEN(C_NOP, NOP, -1);                                         \
          } else {                                                             \
            ERR_OPCODE_SPACE(line_num, NOP, c);                                \
          }                                                                    \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "no", c);                                 \
        }                                                                      \
      } else {                                                                 \
        ERR_INVALID_WORD(line_num, "n", c);                                    \
      }                                                                        \
      break;                                                                   \
    }                                                                          \
                                                                               \
    /* "output" */                                                             \
    case 'o': {                                                                \
      NEXT_CHAR(c, line, idx);                                                 \
      if (c == 'u') {                                                          \
        NEXT_CHAR(c, line, idx);                                               \
        if (c == 't') {                                                        \
          NEXT_CHAR(c, line, idx);                                             \
          if (c == 'p') {                                                      \
            NEXT_CHAR(c, line, idx);                                           \
            if (c == 'u') {                                                    \
              NEXT_CHAR(c, line, idx);                                         \
              if (c == 't') {                                                  \
                NEXT_CHAR(c, line, idx);                                       \
                if (isspace(c)) {                                              \
                  SET_TOKEN(C_OUTPUT, OUTPUT, -1);                             \
                } else {                                                       \
                  ERR_OPCODE_SPACE(line_num, OUTPUT, c);                       \
                }                                                              \
              } else {                                                         \
                ERR_INVALID_WORD(line_num, "outpu", c);                        \
              }                                                                \
            } else {                                                           \
              ERR_INVALID_WORD(line_num, "outp", c);                           \
            }                                                                  \
          } else {                                                             \
            ERR_INVALID_WORD(line_num, "out", c);                              \
          }                                                                    \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "ou", c);                                 \
        }                                                                      \
      } else {                                                                 \
        ERR_INVALID_WORD(line_num, "o", c);                                    \
      }                                                                        \
      break;                                                                   \
    }                                                                          \
                                                                               \
    /* "=>" */                                                                 \
    case '=': {                                                                \
      NEXT_CHAR(c, line, idx);                                                 \
      if (c == '>') {                                                          \
        NEXT_CHAR(c, line, idx);                                               \
        /* Not an opcode -> no whitespace required */                          \
        SET_TOKEN(C_INTO, -1, -1);                                             \
      } else {                                                                 \
        ERR_INVALID_WORD(line_num, "=", c);                                    \
      }                                                                        \
      break;                                                                   \
    }                                                                          \
                                                                               \
    /* "," */                                                                  \
    case ',':                                                                  \
      NEXT_CHAR(c, line, idx);                                                 \
      SET_TOKEN(C_COMMA, -1, -1);                                              \
      break;                                                                   \
                                                                               \
    /* "//" */                                                                 \
    /* NOTE: "\n" must directly follow this case */                            \
    case '/': {                                                                \
      NEXT_CHAR(c, line, idx);                                                 \
      if (c == '/') {                                                          \
        c = '\n';                                                              \
        [[fallthrough]];                                                       \
      } else {                                                                 \
        ERR_INVALID_WORD(line_num, "/", c);                                    \
        break;                                                                 \
      }                                                                        \
    }                                                                          \
                                                                               \
    /* "\n" */                                                                 \
    case '\n': {                                                               \
      SET_TOKEN(C_EOL, -1, -1);                                                \
      newline_flag = true;                                                     \
      break;                                                                   \
    }                                                                          \
                                                                               \
    default: {                                                                 \
      /* Constants */                                                          \
      if (c >= '0' && c <= '9') {                                              \
        int n = (int)(c - '0');                                                \
        NEXT_CHAR(c, line, idx);                                               \
        while (c >= '0' && c <= '9') {                                         \
          n = (10 * n) + (int)(c - '0');                                       \
          NEXT_CHAR(c, line, idx);                                             \
        }                                                                      \
        SET_TOKEN(C_CONSTANT, -1, n);                                          \
      } else {                                                                 \
        ERR_INVALID_WORD(line_num, "", c);                                     \
      }                                                                        \
      break;                                                                   \
    }                                                                          \
    }                                                                          \
  }

#define LINE_BUF_LEN 1024

// Category indices
#define ERROR -1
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

/* String maps */
// Opcodes
char *opcodes[11] = {"load", "store",  "loadI",  "add",    "sub",
                     "mult", "lshift", "rshift", "output", "nop"};

// Other tokens
char *alt_lexemes[4] = {",", "=>", "", "\\n"};

// Syntactic categories
char *categories[11] = {"MEMOP", "LOADI",   "ARITHOP", "OUTPUT",
                        "NOP",   "CONST",   "REG",     "COMMA",
                        "INTO",  "ENDFILE", "NEWLINE"};

typedef struct token {
  int category;
  int opcode;
  int constant;
} token_t;

/* Op record CDLL */
typedef struct operand {
  int source;
  int virtual;
  int physical;
  int next_use;
} operand_t;

typedef struct op {
  // Next and prev ops in program
  struct op *next;
  struct op *prev;

  int line;   // Line number
  int opcode; // Opcode number

  // Operand info
  operand_t operand1;
  operand_t operand2;
  operand_t operand3;
} op_t;

/* Function prototypes */
void print_usage();
int init_linebuf();

int scan_input();
void parse_input();
void read_input();

/* ----- Global variables ----- */
// File
FILE *input; // Input ILOC file

// Scanner
char *line;                // Line buffer
int line_num = 0;          // Current line
size_t len = LINE_BUF_LEN; // getline val
ssize_t nread;             // getline val
bool newline_flag = true;  // Prev char was newline
int idx = 0;               // Position in line buffer
char c;                    // Current char in line buffer
token_t token;             // Current token
bool error_flag = false;   // Set to true if scanning error occurs

// Record list
op_t head;             // CDLL head
op_t *ops_pool_startp; // Start of record memory pool
op_t *ops_poolp;       // Next allocatable chunk of record pool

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
  input = fopen(input_filename, "r");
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

  // Allocate line buffer
  if (init_linebuf() < 0) {
    return 1;
  }

  /* ----- Run appropriate routine ----- */
  if (scan_flag) {
    scan_input();
  } else if (parse_flag) {
    parse_input();
  } else if (read_flag) {
  }

  free(line);
  fclose(input);
  return 0;
}

int scan_input() {
  // Repeatedly fetch next token
  int iter = 1;
  while (token.category != C_EOF) {
    printf("--- Iteration:   %d ---\n", iter);
    NEXT_TOKEN();
    if (!error_flag) {
      PRINT_TOKEN();
    } else {
      error_flag = false;
    }
    iter++;
  }

  PRINT_TOKEN();
  return 0;
}

void parse_input() {}

int init_linebuf() {
  line = calloc(LINE_BUF_LEN, sizeof(char));
  if (line == NULL) {
    perror("malloc");
    return -1;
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

// JUST IN CASE
void next_token() {
  // Fetch next line if previous character was a newline
  if (newline_flag) {
    newline_flag = false;
    line_num++;

    // Get next line
    if ((nread = getline(&line, &len, input)) == -1) {
      SET_TOKEN(C_EOF, -1, -1);
      // break; // NOTE: commented out for function (aot macro)
    }

    // Append \n to line
    line[nread] = '\n';
    line[nread + 1] = '\0';

    // Update char iteration vars
    idx = 0;
    NEXT_CHAR(c, line, idx);
  }

  /* Skip whitespace */
  while (c == '\t' || c == '\r' || c == ' ') {
    NEXT_CHAR(c, line, idx);
  }

  // Build lexeme
  switch (c) {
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
              SET_TOKEN(C_MEMOP, STORE, -1);
            } else {
              ERR_OPCODE_SPACE(line_num, STORE, c);
            }
          } else {
            ERR_INVALID_WORD(line_num, "stor", c);
          }
        } else {
          ERR_INVALID_WORD(line_num, "sto", c);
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
          SET_TOKEN(C_ARITHOP, SUB, -1);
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
              SET_TOKEN(C_LOADI, LOADI, -1);
            } else {
              ERR_OPCODE_SPACE(line_num, LOADI, c);
            }
            // "load"
          } else if (isspace(c)) {
            SET_TOKEN(C_MEMOP, LOAD, -1);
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
                SET_TOKEN(C_ARITHOP, LSHIFT, -1);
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
                SET_TOKEN(C_ARITHOP, RSHIFT, -1);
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
      SET_TOKEN(C_REGISTER, -1, n);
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
            SET_TOKEN(C_ARITHOP, MULT, -1);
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
          SET_TOKEN(C_ARITHOP, ADD, -1);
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
          SET_TOKEN(C_NOP, NOP, -1);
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
                SET_TOKEN(C_OUTPUT, OUTPUT, -1);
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
      SET_TOKEN(C_INTO, -1, -1);
    } else {
      ERR_INVALID_WORD(line_num, "=", c);
    }
    break;
  }

  /* "," */
  case ',':
    NEXT_CHAR(c, line, idx);
    SET_TOKEN(C_COMMA, -1, -1);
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
    SET_TOKEN(C_EOL, -1, -1);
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
      SET_TOKEN(C_CONSTANT, -1, n);
    } else {
      ERR_INVALID_WORD(line_num, "", c);
    }
    break;
  }
  }
}