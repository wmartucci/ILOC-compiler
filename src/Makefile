CC      = gcc
CFLAGS  = -Wall -Wextra -g -O3

OBJ		= 412alloc.o
EXEC 	= 412alloc

all: build

build: ${OBJ}
	${CC} ${CFLAGS} -o ${EXEC} ${OBJ}

${OBJ}: main.c
	${CC} ${CFLAGS} -c $< -o $@

clean:
	${RM} *.o ${EXEC} core.[1-9]*

f:
	clang-format -i -style=file *.c