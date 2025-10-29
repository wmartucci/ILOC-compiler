# TODO: update me
CC      = gcc
CFLAGS  = -Wall -Wextra -g -O3

SRCS    = main.c parser.c renamer.c scheduler.c stack.c operation.c
EXEC 	= 412alloc

all: build

build: ${EXEC}

${EXEC}: ${SRCS}
	${CC} ${CFLAGS} -o $@ $^

clean:
	${RM} *.o ${EXEC} core.[1-9]*

f:
	clang-format -i -style=file *.c