CC      = gcc
CFLAGS  = -Wall -Wextra -g -O3

SRCS    = main.c parser.c renamer.c scheduler.c operation.c graph.c
EXEC 	= schedule

all: build

build: ${EXEC}

${EXEC}: ${SRCS}
	${CC} ${CFLAGS} -o $@ $^

clean:
	${RM} *.o ${EXEC} core.*

f:
	clang-format -i -style=file *.c