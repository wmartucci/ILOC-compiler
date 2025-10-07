#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

int size;

struct stack {
  int top;   // Index of the top element in the stack
  int arr[]; // Array to store stack elements
};

struct stack *init_stack(int maxsize) {
  size = maxsize;

  struct stack *s = malloc(sizeof(struct stack) + size * (sizeof(int)));
  if (s == NULL) {
    perror("malloc");
    return NULL;
  }

  s->top = -1;
  return s;
}

void push(struct stack *s, int value) {
  if (s->top == size - 1) {
    fprintf(stderr, "Stack overflow\n");
    return;
  }
  s->top++;
  s->arr[s->top] = value;
}

bool isEmpty(struct stack *s) { return s->top == -1; }

int pop(struct stack *s) {
  if (isEmpty(s)) {
    fprintf(stderr, "Stack underflow\n");
    return -1;
  }
  int topval = s->arr[s->top];
  s->top--;
  return topval;
}

void print_stack(struct stack *s) {
  printf("STACK TOP\n");
  for (int i = s->top; i >= 0; i--) {
    printf("%d\n", s->arr[i]);
  }
}