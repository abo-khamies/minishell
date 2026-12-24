/*
 * command.h - Internal representation of one parsed command line.
 *
 * The parser (shell.y) only builds these structures. Nothing is executed
 * until the whole line has been parsed successfully.
 */
#ifndef COMMAND_H
#define COMMAND_H

#include <stddef.h>

typedef enum {
    REDIR_IN,       /* < file  */
    REDIR_OUT,      /* > file  */
    REDIR_APPEND    /* >> file */
} RedirType;

typedef struct {
    RedirType type;
    char *path;
} Redirect;

typedef struct {
    char *name;
    char *value;
} Assignment;

/* One simple command: NAME=value words, arguments and redirections. */
typedef struct {
    char **argv;            /* NULL-terminated, ready for execvp() */
    size_t argc;
    Assignment *assigns;    /* assignments written before the command name */
    size_t nassigns;
    Redirect *redirs;       /* kept in the order they were typed */
    size_t nredirs;
} Command;

/* A full line: one command, or left | right, optionally followed by &. */
typedef struct {
    Command *left;
    Command *right;         /* NULL when there is no pipe */
    int background;
} Pipeline;

/* A piece of a command, as handed from one grammar rule to the next. */
typedef enum { ELEM_WORD, ELEM_ASSIGN, ELEM_REDIR } ElementKind;

typedef struct {
    ElementKind kind;
    char *text;             /* word, variable name or file name */
    char *value;            /* only for ELEM_ASSIGN */
    RedirType redir;        /* only for ELEM_REDIR */
} Element;

/* Allocation helpers: they exit the shell if memory runs out. */
void *xrealloc(void *ptr, size_t size);
char *xstrdup(const char *s);

Command *command_new(void);
/* Takes ownership of the strings inside the element. */
void command_add(Command *cmd, Element elem);
void command_free(Command *cmd);

Pipeline *pipeline_new(Command *left, Command *right);
void pipeline_free(Pipeline *p);

#endif
