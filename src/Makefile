CC      = gcc
CFLAGS  = -march=native -funroll-loops -ffast-math -Wall -Wextra -g -O3

SRCS    = main.c parser.c renamer.c scheduler.c graph.c block.c sets.c memwrap.c
EXEC 	= schedule

all: build

build: ${EXEC}

${EXEC}: ${SRCS}
	${CC} ${CFLAGS} -o $@ $^

nop: ${SRCS}
	${CC} -Wall -Wextra -g -O0 -o ${EXEC} $^

clean:
	${RM} *.o ${EXEC} core.* *.log

clean2: clean
	${RM} ../dot/*

f:
	clang-format -i -style=file *.c