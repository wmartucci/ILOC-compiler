CC      = gcc
CFLAGS  = -Wall -Wextra -Werror -g -O3

OBJ		= 412fe.o
EXEC 	= 412fe

all: build

build: ${OBJ}
	${CC} ${CFLAGS} -o ${EXEC} ${OBJ}

${OBJ}: main.c
	${CC} ${CFLAGS} -c $< -o $@

clean:
	${RM} *.o ${EXEC} core.[1-9]*

format:
	clang-format -i -style=file *.c