CC      = gcc
CFLAGS  = -Wall -Wextra -g -O3

OBJS    = main.o parser.o allocator.o stack.o operation.o
EXEC 	= 412alloc

all: build

build: ${EXEC}

%.o: %.c
	${CC} ${CFLAGS} -c $< -o $@

${EXEC}: ${OBJS}
	${CC} ${CFLAGS} -o $@ $^

clean:
	${RM} *.o ${EXEC} core.[1-9]*

f:
	clang-format -i -style=file *.c