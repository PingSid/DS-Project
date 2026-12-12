CC       = gcc
CFLAGS   ?= -std=c11 -Wall -Wextra -Werror -pedantic -O2
LDFLAGS  ?=
TARGET    = maze_solver
OBJS      = main.o maze.o solver.o stack.o queue.o

ifeq ($(OS),Windows_NT)
TARGET := maze_solver.exe
endif

.PHONY: all clean rebuild

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET) $(LDFLAGS)

main.o: main.c maze.h solver.h point.h
	$(CC) $(CFLAGS) -c main.c -o main.o

maze.o: maze.c maze.h point.h
	$(CC) $(CFLAGS) -c maze.c -o maze.o

solver.o: solver.c solver.h maze.h stack.h queue.h point.h
	$(CC) $(CFLAGS) -c solver.c -o solver.o

stack.o: stack.c stack.h point.h
	$(CC) $(CFLAGS) -c stack.c -o stack.o

queue.o: queue.c queue.h point.h
	$(CC) $(CFLAGS) -c queue.c -o queue.o

ifeq ($(OS),Windows_NT)
clean:
	-@del /Q /F $(TARGET) main.o maze.o solver.o stack.o queue.o 2>NUL
else
clean:
	rm -f $(TARGET) main.o maze.o solver.o stack.o queue.o
endif

rebuild: clean all
