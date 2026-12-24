/*
 * builtins.h - Commands that run inside the shell process: cd, pwd, exit.
 */
#ifndef BUILTINS_H
#define BUILTINS_H

/* State that lives as long as the shell does. */
typedef struct {
    int last_status;    /* exit status of the previous command ($?) */
    int should_exit;    /* set by the exit built-in */
} ShellState;

int is_builtin(const char *name);
/* Runs the built-in named argv[0] and returns its exit status. */
int run_builtin(char **argv, ShellState *state);

#endif
