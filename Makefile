# Makefile for minishell
CC      = gcc
CFLAGS  = -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g
OBJS    = main.o command.o expand.o builtins.o executor.o parser.tab.o lex.yy.o

all: minishell

minishell: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

# bison -d also writes parser.tab.h, which the scanner and main.c include
parser.tab.c parser.tab.h: shell.y command.h
	bison -d -o parser.tab.c shell.y

lex.yy.c: shell.l parser.tab.h
	flex -o lex.yy.c shell.l

lex.yy.o main.o parser.tab.o: parser.tab.h command.h
main.o executor.o: executor.h builtins.h command.h
executor.o expand.o: expand.h command.h
builtins.o: builtins.h
command.o: command.h

test: minishell
	sh tests/run_tests.sh

clean:
	rm -f minishell $(OBJS) lex.yy.c parser.tab.c parser.tab.h

.PHONY: all test clean
