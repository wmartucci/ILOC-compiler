#include "parser.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/*
 * Macros
 */

/* Reads the next character into c from the input file. */
#define NEXT_CHAR(c, line, idx) (c = line[idx++])

/* (Scanner) Prints an error for an invalid word. */
#define ERR_INVALID_WORD(line_num, prefix, c)                                  \
  {                                                                            \
    fprintf(stderr, "ERROR %d: \"%s%c\" is not a valid word.\n", line_num,     \
            prefix, c == '\n' ? ' ' : c);                                      \
    c = '\n';                                                                  \
    token.category = ERROR;                                                    \
  }

/* (Scanner) Prints an error about whitespace not following an opcode. */
#define ERR_OPCODE_SPACE(line_num, opcode_num, c)                              \
  {                                                                            \
    fprintf(stderr,                                                            \
            "ERROR %d: opcode \"%s\" must be followed by whitespace.\n",       \
            line_num, opcodes[opcode_num]);                                    \
    c = '\n';                                                                  \
    token.category = ERROR;                                                    \
  }

/* Sets token to the next token the scanner reads from the input stream. */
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
        eof_flag = true;                                                       \
      } else {                                                                 \
                                                                               \
        /* Append \n to line */                                                \
        line[nread] = '\n';                                                    \
        line[nread + 1] = '\0';                                                \
                                                                               \
        /* Update char iteration vars */                                       \
        idx = 0;                                                               \
        NEXT_CHAR(c, line, idx);                                               \
      }                                                                        \
    }                                                                          \
                                                                               \
    if (!eof_flag) {                                                           \
      /* Skip whitespace */                                                    \
      while (c == '\t' || c == '\r' || c == ' ') {                             \
        NEXT_CHAR(c, line, idx);                                               \
      }                                                                        \
                                                                               \
      /* Build lexeme */                                                       \
      switch (c) {                                                             \
      /* "store", "sub" */                                                     \
      case 's': {                                                              \
        NEXT_CHAR(c, line, idx);                                               \
        /* "store" */                                                          \
        if (c == 't') {                                                        \
          NEXT_CHAR(c, line, idx);                                             \
          if (c == 'o') {                                                      \
            NEXT_CHAR(c, line, idx);                                           \
            if (c == 'r') {                                                    \
              NEXT_CHAR(c, line, idx);                                         \
              if (c == 'e') {                                                  \
                NEXT_CHAR(c, line, idx);                                       \
                if (isspace(c)) {                                              \
                  SET_TOKEN(C_MEMOP, STORE, -1);                               \
                } else {                                                       \
                  ERR_OPCODE_SPACE(line_num, STORE, c);                        \
                }                                                              \
              } else {                                                         \
                ERR_INVALID_WORD(line_num, "stor", c);                         \
              }                                                                \
            } else {                                                           \
              ERR_INVALID_WORD(line_num, "sto", c);                            \
            }                                                                  \
          } else {                                                             \
            ERR_INVALID_WORD(line_num, "st", c);                               \
          }                                                                    \
          /* "sub" */                                                          \
        } else if (c == 'u') {                                                 \
          NEXT_CHAR(c, line, idx);                                             \
          if (c == 'b') {                                                      \
            NEXT_CHAR(c, line, idx);                                           \
            if (isspace(c)) {                                                  \
              SET_TOKEN(C_ARITHOP, SUB, -1);                                   \
            } else {                                                           \
              ERR_OPCODE_SPACE(line_num, SUB, c);                              \
            }                                                                  \
          } else {                                                             \
            ERR_INVALID_WORD(line_num, "su", c);                               \
          }                                                                    \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "s", c);                                  \
        }                                                                      \
        break;                                                                 \
      }                                                                        \
                                                                               \
      /* "load", "loadI", "lshift" */                                          \
      case 'l': {                                                              \
        NEXT_CHAR(c, line, idx);                                               \
        if (c == 'o') {                                                        \
          NEXT_CHAR(c, line, idx);                                             \
          if (c == 'a') {                                                      \
            NEXT_CHAR(c, line, idx);                                           \
            if (c == 'd') {                                                    \
              NEXT_CHAR(c, line, idx);                                         \
              /* "loadI" */                                                    \
              if (c == 'I') {                                                  \
                NEXT_CHAR(c, line, idx);                                       \
                if (isspace(c)) {                                              \
                  SET_TOKEN(C_LOADI, LOADI, -1);                               \
                } else {                                                       \
                  ERR_OPCODE_SPACE(line_num, LOADI, c);                        \
                }                                                              \
                /* "load" */                                                   \
              } else if (isspace(c)) {                                         \
                SET_TOKEN(C_MEMOP, LOAD, -1);                                  \
              } else {                                                         \
                ERR_INVALID_WORD(line_num, "load", c);                         \
              }                                                                \
            } else {                                                           \
              ERR_INVALID_WORD(line_num, "loa", c);                            \
            }                                                                  \
          } else {                                                             \
            ERR_INVALID_WORD(line_num, "lo", c);                               \
          }                                                                    \
          /* "lshift" */                                                       \
        } else if (c == 's') {                                                 \
          NEXT_CHAR(c, line, idx);                                             \
          if (c == 'h') {                                                      \
            NEXT_CHAR(c, line, idx);                                           \
            if (c == 'i') {                                                    \
              NEXT_CHAR(c, line, idx);                                         \
              if (c == 'f') {                                                  \
                NEXT_CHAR(c, line, idx);                                       \
                if (c == 't') {                                                \
                  NEXT_CHAR(c, line, idx);                                     \
                  if (isspace(c)) {                                            \
                    SET_TOKEN(C_ARITHOP, LSHIFT, -1);                          \
                  } else {                                                     \
                    ERR_OPCODE_SPACE(line_num, LSHIFT, c);                     \
                  }                                                            \
                } else {                                                       \
                  ERR_INVALID_WORD(line_num, "lshif", c);                      \
                }                                                              \
              } else {                                                         \
                ERR_INVALID_WORD(line_num, "lshi", c);                         \
              }                                                                \
            } else {                                                           \
              ERR_INVALID_WORD(line_num, "lsh", c);                            \
            }                                                                  \
          } else {                                                             \
            ERR_INVALID_WORD(line_num, "ls", c);                               \
          }                                                                    \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "l", c);                                  \
        }                                                                      \
        break;                                                                 \
      }                                                                        \
                                                                               \
      /* "rshift", register */                                                 \
      case 'r': {                                                              \
        NEXT_CHAR(c, line, idx);                                               \
        /* "rshift" */                                                         \
        if (c == 's') {                                                        \
          NEXT_CHAR(c, line, idx);                                             \
          if (c == 'h') {                                                      \
            NEXT_CHAR(c, line, idx);                                           \
            if (c == 'i') {                                                    \
              NEXT_CHAR(c, line, idx);                                         \
              if (c == 'f') {                                                  \
                NEXT_CHAR(c, line, idx);                                       \
                if (c == 't') {                                                \
                  NEXT_CHAR(c, line, idx);                                     \
                  if (isspace(c)) {                                            \
                    SET_TOKEN(C_ARITHOP, RSHIFT, -1);                          \
                  } else {                                                     \
                    ERR_OPCODE_SPACE(line_num, RSHIFT, c);                     \
                  }                                                            \
                } else {                                                       \
                  ERR_INVALID_WORD(line_num, "rshif", c);                      \
                }                                                              \
              } else {                                                         \
                ERR_INVALID_WORD(line_num, "rshi", c);                         \
              }                                                                \
            } else {                                                           \
              ERR_INVALID_WORD(line_num, "rsh", c);                            \
            }                                                                  \
          } else {                                                             \
            ERR_INVALID_WORD(line_num, "rs", c);                               \
          }                                                                    \
          /* Register */                                                       \
        } else if (c >= '0' && c <= '9') {                                     \
          int n = (int)(c - '0');                                              \
          NEXT_CHAR(c, line, idx);                                             \
          while (c >= '0' && c <= '9') {                                       \
            n = (10 * n) + (int)(c - '0');                                     \
            NEXT_CHAR(c, line, idx);                                           \
          }                                                                    \
          SET_TOKEN(C_REGISTER, -1, n);                                        \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "r", c);                                  \
        }                                                                      \
        break;                                                                 \
      }                                                                        \
                                                                               \
      /* "mult" */                                                             \
      case 'm': {                                                              \
        NEXT_CHAR(c, line, idx);                                               \
        if (c == 'u') {                                                        \
          NEXT_CHAR(c, line, idx);                                             \
          if (c == 'l') {                                                      \
            NEXT_CHAR(c, line, idx);                                           \
            if (c == 't') {                                                    \
              NEXT_CHAR(c, line, idx);                                         \
              if (isspace(c)) {                                                \
                SET_TOKEN(C_ARITHOP, MULT, -1);                                \
              } else {                                                         \
                ERR_OPCODE_SPACE(line_num, MULT, c);                           \
              }                                                                \
            } else {                                                           \
              ERR_INVALID_WORD(line_num, "mul", c);                            \
            }                                                                  \
          } else {                                                             \
            ERR_INVALID_WORD(line_num, "mu", c);                               \
          }                                                                    \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "m", c);                                  \
        }                                                                      \
        break;                                                                 \
      }                                                                        \
                                                                               \
      /* "add" */                                                              \
      case 'a': {                                                              \
        NEXT_CHAR(c, line, idx);                                               \
        if (c == 'd') {                                                        \
          NEXT_CHAR(c, line, idx);                                             \
          if (c == 'd') {                                                      \
            NEXT_CHAR(c, line, idx);                                           \
            if (isspace(c)) {                                                  \
              SET_TOKEN(C_ARITHOP, ADD, -1);                                   \
            } else {                                                           \
              ERR_OPCODE_SPACE(line_num, ADD, c);                              \
            }                                                                  \
          } else {                                                             \
            ERR_INVALID_WORD(line_num, "ad", c);                               \
          }                                                                    \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "a", c);                                  \
        }                                                                      \
        break;                                                                 \
      }                                                                        \
                                                                               \
      /* "nop" */                                                              \
      case 'n': {                                                              \
        NEXT_CHAR(c, line, idx);                                               \
        if (c == 'o') {                                                        \
          NEXT_CHAR(c, line, idx);                                             \
          if (c == 'p') {                                                      \
            NEXT_CHAR(c, line, idx);                                           \
            if (isspace(c)) {                                                  \
              SET_TOKEN(C_NOP, NOP, -1);                                       \
            } else {                                                           \
              ERR_OPCODE_SPACE(line_num, NOP, c);                              \
            }                                                                  \
          } else {                                                             \
            ERR_INVALID_WORD(line_num, "no", c);                               \
          }                                                                    \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "n", c);                                  \
        }                                                                      \
        break;                                                                 \
      }                                                                        \
                                                                               \
      /* "output" */                                                           \
      case 'o': {                                                              \
        NEXT_CHAR(c, line, idx);                                               \
        if (c == 'u') {                                                        \
          NEXT_CHAR(c, line, idx);                                             \
          if (c == 't') {                                                      \
            NEXT_CHAR(c, line, idx);                                           \
            if (c == 'p') {                                                    \
              NEXT_CHAR(c, line, idx);                                         \
              if (c == 'u') {                                                  \
                NEXT_CHAR(c, line, idx);                                       \
                if (c == 't') {                                                \
                  NEXT_CHAR(c, line, idx);                                     \
                  if (isspace(c)) {                                            \
                    SET_TOKEN(C_OUTPUT, OUTPUT, -1);                           \
                  } else {                                                     \
                    ERR_OPCODE_SPACE(line_num, OUTPUT, c);                     \
                  }                                                            \
                } else {                                                       \
                  ERR_INVALID_WORD(line_num, "outpu", c);                      \
                }                                                              \
              } else {                                                         \
                ERR_INVALID_WORD(line_num, "outp", c);                         \
              }                                                                \
            } else {                                                           \
              ERR_INVALID_WORD(line_num, "out", c);                            \
            }                                                                  \
          } else {                                                             \
            ERR_INVALID_WORD(line_num, "ou", c);                               \
          }                                                                    \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "o", c);                                  \
        }                                                                      \
        break;                                                                 \
      }                                                                        \
                                                                               \
      /* "=>" */                                                               \
      case '=': {                                                              \
        NEXT_CHAR(c, line, idx);                                               \
        if (c == '>') {                                                        \
          NEXT_CHAR(c, line, idx);                                             \
          /* Not an opcode -> no whitespace required */                        \
          SET_TOKEN(C_INTO, -1, -1);                                           \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "=", c);                                  \
        }                                                                      \
        break;                                                                 \
      }                                                                        \
                                                                               \
      /* "," */                                                                \
      case ',':                                                                \
        NEXT_CHAR(c, line, idx);                                               \
        SET_TOKEN(C_COMMA, -1, -1);                                            \
        break;                                                                 \
                                                                               \
      /* "//" */                                                               \
      /* NOTE: "\n" must directly follow this case */                          \
      case '/': {                                                              \
        NEXT_CHAR(c, line, idx);                                               \
        if (c == '/') {                                                        \
          c = '\n';                                                            \
          [[fallthrough]];                                                     \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "/", c);                                  \
          break;                                                               \
        }                                                                      \
      }                                                                        \
                                                                               \
      /* "\n" */                                                               \
      case '\n': {                                                             \
        SET_TOKEN(C_EOL, -1, -1);                                              \
        newline_flag = true;                                                   \
        break;                                                                 \
      }                                                                        \
                                                                               \
      default: {                                                               \
        /* Constants */                                                        \
        if (c >= '0' && c <= '9') {                                            \
          int n = (int)(c - '0');                                              \
          NEXT_CHAR(c, line, idx);                                             \
          while (c >= '0' && c <= '9') {                                       \
            n = (10 * n) + (int)(c - '0');                                     \
            NEXT_CHAR(c, line, idx);                                           \
          }                                                                    \
          SET_TOKEN(C_CONSTANT, -1, n);                                        \
        } else {                                                               \
          ERR_INVALID_WORD(line_num, "", c);                                   \
        }                                                                      \
        break;                                                                 \
      }                                                                        \
      }                                                                        \
    }                                                                          \
  }

/* Prints the current token. */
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

/* Sets the global token value. */
#define SET_TOKEN(cat, opc, cons)                                              \
  {                                                                            \
    token.category = cat;                                                      \
    token.opcode = opc;                                                        \
    token.constant = cons;                                                     \
  }

/* Prints an error with the current line number. */
#define ERR_STR(msg)                                                           \
  {                                                                            \
    c = '\n';                                                                  \
    fprintf(stderr, "ERROR %d: %s\n", line_num, msg);                          \
    error_flag = true;                                                         \
  }

/* Inserts a record into the record CDLL. */
#define RECORD_LIST_INSERT(new)                                                \
  {                                                                            \
    new->next = rec_list_head;                                                 \
    new->prev = rec_list_head->prev;                                           \
    rec_list_head->prev->next = new;                                           \
    rec_list_head->prev = new;                                                 \
  }

/**
 * Increments the pointer to the current record (like calling `malloc` to get a
 * new record).
 */
#define INC_RECP()                                                             \
  {                                                                            \
    cur_recp++;                                                                \
    if ((uintptr_t)cur_recp >= cur_pool->end) {                                \
      /* Current record pool has been filled. Need to allocate a new one. */   \
      rec_pool_t *new_pool = alloc_rec_pool();                                 \
                                                                               \
      /* Add new pool to pool LL. */                                           \
      cur_pool->next = new_pool;                                               \
                                                                               \
      /* Update cur_pool. */                                                   \
      cur_pool = new_pool;                                                     \
                                                                               \
      /* Update cur_recp to start of new pool. */                              \
      cur_recp = cur_pool->start;                                              \
    }                                                                          \
  }

#define LINE_BUF_LEN 1024
#define REC_POOL_SIZE 2000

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

#define EXTRANEOUS "Extraneous token after valid operation."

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

/* A token generated by the scanner. */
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

/* An internal representation record of an ILOC operation. */
typedef struct record {
  // Next and prev record in program
  struct record *next;
  struct record *prev;

  int line;   // Line number. ENCODES max_reg IN HEAD
  int opcode; // Opcode number. ENCODES opcount IN HEAD

  // Operand info
  operand_t operand1;
  operand_t operand2;
  operand_t operand3;
} record_t;

/* A block of memory for ILOC records. */
typedef struct rec_pool {
  struct rec_pool *next; // Next record pool in LL
  record_t *start;       // Pointer to record memory block
  uintptr_t end;         // End address of record memory block
} rec_pool_t;

/* Function prototypes */
void print_usage();
int init_linebuf();
int init_record_list();

int init_rec_pool_list();
rec_pool_t *alloc_rec_pool();
void free_rec_pool_list();

void scan_input();
int parse_input();
void printir();

record_t *parse_block();

/* ----- Global variables ----- */
// File
FILE *input; // Input ILOC file

// Scanner
char *line;                // Line buffer
int line_num = 0;          // Current line
size_t len = LINE_BUF_LEN; // getline val
ssize_t nread;             // getline val
bool newline_flag = true;  // Prev char was newline
bool eof_flag = false;     // EOF reached
int idx = 0;               // Position in line buffer
char c;                    // Current char in line buffer
token_t token;             // Current token

// Record list for internal representation
record_t *rec_list_head; // CDLL head

// Record pool list for mass record allocation
record_t *cur_recp;             // Current rec pool
rec_pool_t *rec_pool_list_head; // Head of rec pool LL
rec_pool_t *cur_pool;           // Currently active rec pool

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

  /*
   * Run appropriate routine
   */
  if (scan_flag) {
    scan_input();
  } else {
    // Initialize IR record pool
    // if (init_rec_pool_list() < 0) {
    //   return 1;
    // }

    // if (init_record_list() < 0) {
    //   return 1;
    // }

    record_t *result = parse_block();
    int opcount = result->opcode;
    int max_reg = result->line;

    printf("max reg = %d\n", max_reg);
    
    // int opcount = parse_input();
    if (parse_flag) {
      if (opcount < 0) {
        printf("Parse found errors.\n");
      } else {
        printf("Parse succeeded. Processed %d operations.\n", opcount);
      }
    } else if (read_flag) {
      if (opcount < 0) {
        printf("\nDue to syntax errors, run terminates.\n");
      } else {
        printir();
      }
    }

    free_rec_pool_list();
  }

  free(line);
  fclose(input);
  return 0;
}

/* Scans and prints the tokens from the input file. */
void scan_input() {
  // Repeatedly fetch next token
  while (token.category != C_EOF) {
    NEXT_TOKEN();
    if (token.category != ERROR) {
      PRINT_TOKEN();
    }
  }
}

/* Parses the token stream from the scanner and builds the IR. */
int parse_input() {
  int src1, src2, src3;
  int opcount = 0;
  bool error_flag = false;

  do {
    NEXT_TOKEN();
    cur_recp->line = line_num;
    cur_recp->opcode = token.opcode;

    switch (token.category) {
    case C_MEMOP: {
      NEXT_TOKEN();
      if (token.category == C_REGISTER) {
        src1 = token.constant;
        NEXT_TOKEN();
        if (token.category == C_INTO) {
          NEXT_TOKEN();
          if (token.category == C_REGISTER) {
            src3 = token.constant;
            NEXT_TOKEN();
            if (token.category == C_EOL) {
              cur_recp->operand1.source = src1;
              cur_recp->operand3.source = src3;

              RECORD_LIST_INSERT(cur_recp);
              opcount++;
              INC_RECP();
            } else {
              ERR_STR(EXTRANEOUS)
            }
          } else {
            ERR_STR("Missing target register in load or store.");
          }
        } else {
          ERR_STR("Missing '=>' in load or store.");
        }
      } else {
        ERR_STR("Missing source register in load or store.");
      }
      break;
    }

    case C_LOADI: {
      NEXT_TOKEN();
      if (token.category == C_CONSTANT) {
        src1 = token.constant;
        NEXT_TOKEN();
        if (token.category == C_INTO) {
          NEXT_TOKEN();
          if (token.category == C_REGISTER) {
            src3 = token.constant;
            NEXT_TOKEN();
            if (token.category == C_EOL) {
              cur_recp->operand1.source = src1;
              cur_recp->operand3.source = src3;

              RECORD_LIST_INSERT(cur_recp);
              opcount++;
              INC_RECP();
            } else {
              ERR_STR(EXTRANEOUS)
            }
          } else {
            ERR_STR("Missing register in loadI.");
          }
        } else {
          ERR_STR("Missing '=>' in loadI.");
        }
      } else {
        ERR_STR("Missing constant in loadI.");
      }
      break;
    }

    case C_ARITHOP: {
      NEXT_TOKEN();
      if (token.category == C_REGISTER) {
        src1 = token.constant;
        NEXT_TOKEN();
        if (token.category == C_COMMA) {
          NEXT_TOKEN();
          if (token.category == C_REGISTER) {
            src2 = token.constant;
            NEXT_TOKEN();
            if (token.category == C_INTO) {
              NEXT_TOKEN();
              if (token.category == C_REGISTER) {
                src3 = token.constant;
                NEXT_TOKEN();
                if (token.category == C_EOL) {
                  cur_recp->operand1.source = src1;
                  cur_recp->operand2.source = src2;
                  cur_recp->operand3.source = src3;

                  RECORD_LIST_INSERT(cur_recp);
                  opcount++;
                  INC_RECP();
                } else {
                  ERR_STR(EXTRANEOUS)
                }
              } else {
                ERR_STR("Missing target register in arithop.");
              }
            } else {
              ERR_STR("Missing '=>' in arithop.");
            }
          } else {
            ERR_STR("Missing 2nd source register in arithop.");
          }
        } else {
          ERR_STR("Missing comma between registers in arithop.");
        }
      } else {
        ERR_STR("Missing 1st source register in arithop.");
      }
      break;
    }

    case C_OUTPUT: {
      NEXT_TOKEN();
      if (token.category == C_CONSTANT) {
        src1 = token.constant;
        NEXT_TOKEN();
        if (token.category == C_EOL) {
          cur_recp->operand1.source = src1;

          RECORD_LIST_INSERT(cur_recp);
          opcount++;
          INC_RECP();
        } else {
          ERR_STR(EXTRANEOUS);
        }
      } else {
        ERR_STR("Missing constant in output.");
      }
      break;
    }

    case C_NOP: {
      NEXT_TOKEN();
      if (token.category == C_EOL) {
        RECORD_LIST_INSERT(cur_recp);
        opcount++;
        INC_RECP();
      } else {
        ERR_STR(EXTRANEOUS);
      }
      break;
    }

    default: {
      break;
    }
    }
  } while (token.category != C_EOF);

  if (error_flag) {
    return -1;
  }
  return opcount;
}

record_t *parse_block() {
  // Initialize record pool tracker
  if (init_rec_pool_list() < 0) {
    return NULL;
  }

  // Initialize IR CDLL
  if (init_record_list() < 0) {
    return NULL;
  }

  int src1, src2, src3;
  int opcount = 0;
  int max_reg = -1;
  bool error_flag = false;

  do {
    NEXT_TOKEN();
    cur_recp->line = line_num;
    cur_recp->opcode = token.opcode;

    switch (token.category) {
    case C_MEMOP: {
      NEXT_TOKEN();
      if (token.category == C_REGISTER) {
        src1 = token.constant;
        NEXT_TOKEN();
        if (token.category == C_INTO) {
          NEXT_TOKEN();
          if (token.category == C_REGISTER) {
            src3 = token.constant;
            NEXT_TOKEN();
            if (token.category == C_EOL) {
              cur_recp->operand1.source = src1;
              cur_recp->operand3.source = src3;

              if (src1 > max_reg) {
                max_reg = src1;
              }

              if (src3 > max_reg) {
                max_reg = src3;
              }

              RECORD_LIST_INSERT(cur_recp);
              opcount++;
              INC_RECP();
            } else {
              ERR_STR(EXTRANEOUS)
            }
          } else {
            ERR_STR("Missing target register in load or store.");
          }
        } else {
          ERR_STR("Missing '=>' in load or store.");
        }
      } else {
        ERR_STR("Missing source register in load or store.");
      }
      break;
    }

    case C_LOADI: {
      NEXT_TOKEN();
      if (token.category == C_CONSTANT) {
        src1 = token.constant;
        NEXT_TOKEN();
        if (token.category == C_INTO) {
          NEXT_TOKEN();
          if (token.category == C_REGISTER) {
            src3 = token.constant;
            NEXT_TOKEN();
            if (token.category == C_EOL) {
              cur_recp->operand1.source = src1;
              cur_recp->operand3.source = src3;

              if (src3 > max_reg) {
                max_reg = src3;
              }

              RECORD_LIST_INSERT(cur_recp);
              opcount++;
              INC_RECP();
            } else {
              ERR_STR(EXTRANEOUS)
            }
          } else {
            ERR_STR("Missing register in loadI.");
          }
        } else {
          ERR_STR("Missing '=>' in loadI.");
        }
      } else {
        ERR_STR("Missing constant in loadI.");
      }
      break;
    }

    case C_ARITHOP: {
      NEXT_TOKEN();
      if (token.category == C_REGISTER) {
        src1 = token.constant;
        NEXT_TOKEN();
        if (token.category == C_COMMA) {
          NEXT_TOKEN();
          if (token.category == C_REGISTER) {
            src2 = token.constant;
            NEXT_TOKEN();
            if (token.category == C_INTO) {
              NEXT_TOKEN();
              if (token.category == C_REGISTER) {
                src3 = token.constant;
                NEXT_TOKEN();
                if (token.category == C_EOL) {
                  cur_recp->operand1.source = src1;
                  cur_recp->operand2.source = src2;
                  cur_recp->operand3.source = src3;

                  if (src1 > max_reg) {
                    max_reg = src1;
                  }

                  if (src2 > max_reg) {
                    max_reg = src2;
                  }

                  if (src3 > max_reg) {
                    max_reg = src3;
                  }

                  RECORD_LIST_INSERT(cur_recp);
                  opcount++;
                  INC_RECP();
                } else {
                  ERR_STR(EXTRANEOUS)
                }
              } else {
                ERR_STR("Missing target register in arithop.");
              }
            } else {
              ERR_STR("Missing '=>' in arithop.");
            }
          } else {
            ERR_STR("Missing 2nd source register in arithop.");
          }
        } else {
          ERR_STR("Missing comma between registers in arithop.");
        }
      } else {
        ERR_STR("Missing 1st source register in arithop.");
      }
      break;
    }

    case C_OUTPUT: {
      NEXT_TOKEN();
      if (token.category == C_CONSTANT) {
        src1 = token.constant;
        NEXT_TOKEN();
        if (token.category == C_EOL) {
          cur_recp->operand1.source = src1;

          RECORD_LIST_INSERT(cur_recp);
          opcount++;
          INC_RECP();
        } else {
          ERR_STR(EXTRANEOUS);
        }
      } else {
        ERR_STR("Missing constant in output.");
      }
      break;
    }

    case C_NOP: {
      NEXT_TOKEN();
      if (token.category == C_EOL) {
        RECORD_LIST_INSERT(cur_recp);
        opcount++;
        INC_RECP();
      } else {
        ERR_STR(EXTRANEOUS);
      }
      break;
    }

    default: {
      break;
    }
    }
  } while (token.category != C_EOF);

  if (error_flag) {
    return NULL;
  }

  // NOTE: special encodings for header!
  rec_list_head->opcode = opcount;
  rec_list_head->line = max_reg;

  return rec_list_head;
}

/* Initializes the line buffer for scanning. */
int init_linebuf() {
  line = calloc(LINE_BUF_LEN, sizeof(char));
  if (line == NULL) {
    perror("malloc");
    return -1;
  }
  return 0;
}

/* Initializes the CDLL of ILOC records. */
int init_record_list() {
  rec_list_head = malloc(sizeof(record_t));
  if (rec_list_head == NULL) {
    return -1;
  }

  rec_list_head->prev = rec_list_head;
  rec_list_head->next = rec_list_head;

  return 0;
}

/*
 * Allocates the head record pool, sets its end address field, and sets cur_pool
 * to its pool's start address.
 */
int init_rec_pool_list() {
  rec_pool_list_head = alloc_rec_pool();
  if (rec_pool_list_head == NULL) {
    return -1;
  }

  cur_pool = rec_pool_list_head;
  cur_recp = cur_pool->start;

  return 0;
}

/*
 * Allocates a new node for the record pool list and its corresponding record
 * pool. Sets the `end` field.
 */
rec_pool_t *alloc_rec_pool() {
  rec_pool_t *pool = malloc(sizeof(rec_pool_t));
  if (pool == NULL) {
    return NULL;
  }

  pool->next = NULL;
  pool->start = malloc(REC_POOL_SIZE * sizeof(record_t));
  if (pool->start == NULL) {
    free(pool);
    return NULL;
  }
  pool->end = (uintptr_t)pool->start + REC_POOL_SIZE * sizeof(record_t);

  return pool;
}

/*
 * Frees each node and its corresponding record pool from the record pool list.
 */
void free_rec_pool_list() {
  rec_pool_t *cur = rec_pool_list_head;
  rec_pool_t *next;

  while (cur != NULL) {
    next = cur->next;
    free(cur->start);
    free(cur);
    cur = next;
  }
}

/* Prints a readable version of the IR. */
void printir() {
  // Iterate over CDLL of records
  for (record_t *rec = rec_list_head->next; rec != rec_list_head;
       rec = rec->next) {
    printf("%s ", opcodes[rec->opcode]);

    switch (rec->opcode) {
    case LOAD:
    case STORE:
      printf("[ sr%d ], [ ], [ sr%d ]", rec->operand1.source,
             rec->operand3.source);
      break;
    case LOADI:
      printf("[ val %d ], [ ], [ sr%d ]", rec->operand1.source,
             rec->operand3.source);
      break;
    case ADD:
    case SUB:
    case MULT:
    case LSHIFT:
    case RSHIFT:
      printf("[ sr%d ], [ sr%d ], [ sr%d ]", rec->operand1.source,
             rec->operand2.source, rec->operand3.source);
      break;
    case OUTPUT:
      printf("[ val %d ], [ ], [ ]", rec->operand1.source);
      break;
    case NOP:
      printf("[ ], [ ], [ ]");
      break;
    default:
      printf("INVALID RECORD CATEGORY!!!");
      break;
    }
    printf("\n");
  }
}

/* Prints directions for running the program. */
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