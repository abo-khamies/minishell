/*
 * command.c - Construction and destruction of the command structures.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "command.h"

void *xrealloc(void *ptr, size_t size)
{
    void *p = realloc(ptr, size);
    if (p == NULL) {
        perror("minishell: out of memory");
        exit(EXIT_FAILURE);
    }
    return p;
}

char *xstrdup(const char *s)
{
    size_t n = strlen(s) + 1;
    return memcpy(xrealloc(NULL, n), s, n);
}

Command *command_new(void)
{
    Command *cmd = xrealloc(NULL, sizeof *cmd);
    memset(cmd, 0, sizeof *cmd);
    cmd->argv = xrealloc(NULL, sizeof *cmd->argv);
    cmd->argv[0] = NULL;
    return cmd;
}

static void add_word(Command *cmd, char *word)
{
    /* +2: the new word and the terminating NULL. */
    cmd->argv = xrealloc(cmd->argv, (cmd->argc + 2) * sizeof *cmd->argv);
    cmd->argv[cmd->argc++] = word;
    cmd->argv[cmd->argc] = NULL;
}

void command_add(Command *cmd, Element elem)
{
    switch (elem.kind) {
    case ELEM_WORD:
        add_word(cmd, elem.text);
        break;

    case ELEM_ASSIGN:
        if (cmd->argc == 0) {
            cmd->assigns = xrealloc(cmd->assigns,
                                    (cmd->nassigns + 1) * sizeof *cmd->assigns);
            cmd->assigns[cmd->nassigns].name = elem.text;
            cmd->assigns[cmd->nassigns].value = elem.value;
            cmd->nassigns++;
        } else {
            /* After the command name, NAME=value is an ordinary argument. */
            size_t len = strlen(elem.text) + strlen(elem.value) + 2;
            char *word = xrealloc(NULL, len);
            snprintf(word, len, "%s=%s", elem.text, elem.value);
            free(elem.text);
            free(elem.value);
            add_word(cmd, word);
        }
        break;

    case ELEM_REDIR:
        cmd->redirs = xrealloc(cmd->redirs,
                               (cmd->nredirs + 1) * sizeof *cmd->redirs);
        cmd->redirs[cmd->nredirs].type = elem.redir;
        cmd->redirs[cmd->nredirs].path = elem.text;
        cmd->nredirs++;
        break;
    }
}

void command_free(Command *cmd)
{
    size_t i;

    if (cmd == NULL)
        return;
    for (i = 0; i < cmd->argc; i++)
        free(cmd->argv[i]);
    for (i = 0; i < cmd->nassigns; i++) {
        free(cmd->assigns[i].name);
        free(cmd->assigns[i].value);
    }
    for (i = 0; i < cmd->nredirs; i++)
        free(cmd->redirs[i].path);
    free(cmd->argv);
    free(cmd->assigns);
    free(cmd->redirs);
    free(cmd);
}

Pipeline *pipeline_new(Command *left, Command *right)
{
    Pipeline *p = xrealloc(NULL, sizeof *p);
    p->left = left;
    p->right = right;
    p->background = 0;
    return p;
}

void pipeline_free(Pipeline *p)
{
    if (p == NULL)
        return;
    command_free(p->left);
    command_free(p->right);
    free(p);
}
