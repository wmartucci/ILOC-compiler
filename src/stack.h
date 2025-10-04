#include <stdbool.h>

typedef struct stack stack;

stack *init_stack(int);
void push(stack *, int);
int pop(stack *);
bool isEmpty(stack *);
void print_stack(stack *);