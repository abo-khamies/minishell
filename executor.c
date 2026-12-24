/*
 * executor.c - Process creation, redirection and the single pipeline.
 */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "executor.h"
#include "expand.h"

/* Makes target refer to the same file as fd, then closes fd. */
static int move_fd(int fd, int target)
{
    if (fd == target)
        return 0;
    if (dup2(fd, target) < 0) {
        perror("minishell: dup2");
        close(fd);
        return -1;
    }
    close(fd);
    return 0;
}

/* Opens every redirection in order; the last one for each stream wins. */
static int apply_redirections(const Command *cmd)
{
    for (size_t i = 0; i < cmd->nredirs; i++) {
        const Redirect *r = &cmd->redirs[i];
        int fd, target = STDOUT_FILENO;

        if (r->type == REDIR_IN) {
            fd = open(r->path, O_RDONLY);
            target = STDIN_FILENO;
        } else {
            int mode = (r->type == REDIR_APPEND) ? O_APPEND : O_TRUNC;
            fd = open(r->path, O_WRONLY | O_CREAT | mode, 0666);
        }
        if (fd < 0) {
            fprintf(stderr, "minishell: %s: %s\n", r->path, strerror(errno));
            return -1;
        }
        if (move_fd(fd, target) < 0)
            return -1;
    }
    return 0;
}

static void apply_assignments(const Command *cmd)
{
    for (size_t i = 0; i < cmd->nassigns; i++) {
        if (setenv(cmd->assigns[i].name, cmd->assigns[i].value, 1) != 0)
            perror("minishell: setenv");
    }
}

/*
 * Runs a command that has no program to exec (a built-in, or only
 * assignments and redirections) inside the shell itself. stdin and stdout
 * are saved first and restored afterwards.
 */
static int run_in_shell(const Command *cmd, ShellState *state)
{
    int saved_in = fcntl(STDIN_FILENO, F_DUPFD_CLOEXEC, 10);
    int saved_out = fcntl(STDOUT_FILENO, F_DUPFD_CLOEXEC, 10);
    int status = 1;
    char **old_values = NULL;

    fflush(stdout);
    if (apply_redirections(cmd) == 0) {
        if (cmd->argc == 0) {
            apply_assignments(cmd);         /* NAME=value on its own line */
            status = 0;
        } else {
            /* NAME=value before a built-in only lasts for that command. */
            old_values = xrealloc(NULL, (cmd->nassigns + 1) * sizeof *old_values);
            for (size_t i = 0; i < cmd->nassigns; i++) {
                const char *v = getenv(cmd->assigns[i].name);
                old_values[i] = v ? xstrdup(v) : NULL;
                setenv(cmd->assigns[i].name, cmd->assigns[i].value, 1);
            }
            status = run_builtin(cmd->argv, state);
            for (size_t i = cmd->nassigns; i-- > 0; ) {
                if (old_values[i] != NULL)
                    setenv(cmd->assigns[i].name, old_values[i], 1);
                else
                    unsetenv(cmd->assigns[i].name);
                free(old_values[i]);
            }
            free(old_values);
        }
    }
    fflush(stdout);

    if (saved_in >= 0)
        move_fd(saved_in, STDIN_FILENO);
    if (saved_out >= 0)
        move_fd(saved_out, STDOUT_FILENO);
    return status;
}

/* Body of a child process. Never returns. */
static void run_child(const Command *cmd, ShellState *state)
{
    signal(SIGINT, SIG_DFL);
    signal(SIGQUIT, SIG_DFL);

    if (apply_redirections(cmd) < 0)
        _exit(1);
    apply_assignments(cmd);

    if (cmd->argc == 0)
        _exit(0);
    if (is_builtin(cmd->argv[0])) {
        int status = run_builtin(cmd->argv, state);
        fflush(stdout);
        _exit(status);
    }

    execvp(cmd->argv[0], cmd->argv);    /* searches PATH if there is no '/' */

    int err = errno;
    if (err == ENOENT && strchr(cmd->argv[0], '/') == NULL)
        fprintf(stderr, "minishell: %s: command not found\n", cmd->argv[0]);
    else
        fprintf(stderr, "minishell: %s: %s\n", cmd->argv[0], strerror(err));
    _exit(err == ENOENT ? 127 : 126);
}

/*
 * Forks a child for cmd. in_fd/out_fd become its stdin/stdout (-1 means
 * unchanged) and unused_fd is the other end of the pipe, which it must close.
 */
static pid_t spawn(const Command *cmd, ShellState *state, int background,
                   int in_fd, int out_fd, int unused_fd)
{
    pid_t pid;

    fflush(stdout);
    pid = fork();
    if (pid < 0) {
        perror("minishell: fork");
        return -1;
    }
    if (pid > 0)
        return pid;

    if (unused_fd >= 0)
        close(unused_fd);
    if (background) {
        /* Own process group, so Ctrl-C does not reach it; no terminal input. */
        setpgid(0, 0);
        if (in_fd < 0)
            in_fd = open("/dev/null", O_RDONLY);
    }
    if (in_fd >= 0 && move_fd(in_fd, STDIN_FILENO) < 0)
        _exit(1);
    if (out_fd >= 0 && move_fd(out_fd, STDOUT_FILENO) < 0)
        _exit(1);
    run_child(cmd, state);
    return -1;  /* not reached */
}

/* Waits for one child and converts its wait status to an exit status. */
static int wait_for(pid_t pid)
{
    int status;

    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            perror("minishell: waitpid");
            return 1;
        }
    }
    if (WIFSIGNALED(status)) {
        if (WTERMSIG(status) == SIGINT)
            fputc('\n', stderr);
        return 128 + WTERMSIG(status);
    }
    return WEXITSTATUS(status);
}

static int run_simple(const Command *cmd, ShellState *state, int background)
{
    if (!background && (cmd->argc == 0 || is_builtin(cmd->argv[0])))
        return run_in_shell(cmd, state);

    pid_t pid = spawn(cmd, state, background, -1, -1, -1);
    if (pid < 0)
        return 1;
    if (background) {
        fprintf(stderr, "[background] %ld\n", (long)pid);
        return 0;
    }
    return wait_for(pid);
}

/* left | right: two children joined by one pipe. */
static int run_pipe(const Pipeline *p, ShellState *state)
{
    int fds[2];
    pid_t left, right = -1;

    if (pipe(fds) < 0) {
        perror("minishell: pipe");
        return 1;
    }
    left = spawn(p->left, state, p->background, -1, fds[1], fds[0]);
    if (left >= 0)
        right = spawn(p->right, state, p->background, fds[0], -1, fds[1]);

    /* The parent must close both ends, or 'right' never sees end-of-file. */
    close(fds[0]);
    close(fds[1]);

    if (p->background) {
        if (right > 0)
            fprintf(stderr, "[background] %ld %ld\n", (long)left, (long)right);
        return right > 0 ? 0 : 1;
    }

    int status = 1;
    if (left > 0)
        wait_for(left);
    if (right > 0)
        status = wait_for(right);   /* status of the last command */
    return status;
}

void execute_pipeline(Pipeline *p, ShellState *state)
{
    if (expand_command(p->left, state->last_status) < 0 ||
        (p->right && expand_command(p->right, state->last_status) < 0)) {
        state->last_status = 1;
        return;
    }
    if (p->right != NULL)
        state->last_status = run_pipe(p, state);
    else
        state->last_status = run_simple(p->left, state, p->background);
}

void reap_background(void)
{
    while (waitpid(-1, NULL, WNOHANG) > 0)
        ;
}
