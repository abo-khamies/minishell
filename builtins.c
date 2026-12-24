/*
 * builtins.c - cd, pwd and exit.
 */
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "builtins.h"

int is_builtin(const char *name)
{
    return strcmp(name, "cd") == 0 || strcmp(name, "pwd") == 0 ||
           strcmp(name, "exit") == 0;
}

/* cd [dir]: without an argument it goes to $HOME and says so. */
static int builtin_cd(char **argv)
{
    char before[PATH_MAX], after[PATH_MAX];
    const char *dir = argv[1];

    if (dir != NULL && argv[2] != NULL) {
        fprintf(stderr, "minishell: cd: too many arguments\n");
        return 1;
    }
    if (dir == NULL) {
        dir = getenv("HOME");
        if (dir == NULL || dir[0] == '\0') {
            fprintf(stderr, "minishell: cd: no directory given and HOME is not set\n");
            return 1;
        }
        fprintf(stderr, "minishell: cd: no directory given, going to %s\n", dir);
    }

    int have_before = getcwd(before, sizeof before) != NULL;
    if (chdir(dir) != 0) {
        fprintf(stderr, "minishell: cd: %s: %s\n", dir, strerror(errno));
        return 1;
    }
    /* Keep $PWD and $OLDPWD correct for later commands. */
    if (have_before)
        setenv("OLDPWD", before, 1);
    if (getcwd(after, sizeof after) != NULL)
        setenv("PWD", after, 1);
    return 0;
}

static int builtin_pwd(void)
{
    char cwd[PATH_MAX];

    if (getcwd(cwd, sizeof cwd) == NULL) {
        perror("minishell: pwd");
        return 1;
    }
    if (puts(cwd) == EOF || fflush(stdout) == EOF) {
        perror("minishell: pwd");
        clearerr(stdout);
        return 1;
    }
    return 0;
}

/* exit [n]: asks the main loop to stop, so that it can free its memory. */
static int builtin_exit(char **argv, ShellState *state)
{
    char *end;
    long code;

    if (argv[1] == NULL) {
        state->should_exit = 1;
        return state->last_status;
    }
    errno = 0;
    code = strtol(argv[1], &end, 10);
    if (errno != 0 || end == argv[1] || *end != '\0') {
        fprintf(stderr, "minishell: exit: %s: numeric argument required\n", argv[1]);
        state->should_exit = 1;
        return 2;
    }
    if (argv[2] != NULL) {
        fprintf(stderr, "minishell: exit: too many arguments\n");
        return 1;
    }
    state->should_exit = 1;
    return (int)(code & 0xff);
}

int run_builtin(char **argv, ShellState *state)
{
    if (strcmp(argv[0], "cd") == 0)
        return builtin_cd(argv);
    if (strcmp(argv[0], "pwd") == 0)
        return builtin_pwd();
    return builtin_exit(argv, state);
}
