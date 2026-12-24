/*
 * executor.h - Runs a parsed Pipeline using fork, execvp, pipe and dup2.
 */
#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "builtins.h"
#include "command.h"

/* Expands and runs p, and stores the result in state->last_status. */
void execute_pipeline(Pipeline *p, ShellState *state);

/* Collects finished background children so they do not stay zombies. */
void reap_background(void);

#endif
