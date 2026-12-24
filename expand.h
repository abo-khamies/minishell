/*
 * expand.h - $VAR expansion, applied after parsing and before execution.
 */
#ifndef EXPAND_H
#define EXPAND_H

#include "command.h"

/*
 * Expands $VAR, ${VAR} and $? in every argument, assignment value and file
 * name of cmd. Returns 0, or -1 (after printing a message) if a redirection
 * target expands to nothing.
 */
int expand_command(Command *cmd, int last_status);

#endif
