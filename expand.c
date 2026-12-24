/*
 * expand.c - $VAR expansion.
 *
 * Expansion happens on individual words produced by the scanner, so the
 * command line itself is never re-tokenized here.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "expand.h"

/* A growable string. */
typedef struct {
    char *data;
    size_t len;
    size_t cap;
} Buffer;

static void buffer_append(Buffer *b, const char *s, size_t n)
{
    if (b->len + n + 1 > b->cap) {
        b->cap = (b->len + n + 1) * 2;
        b->data = xrealloc(b->data, b->cap);
    }
    memcpy(b->data + b->len, s, n);
    b->len += n;
    b->data[b->len] = '\0';
}

static int is_name_start(char c)
{
    return isalpha((unsigned char)c) || c == '_';
}

static int is_name_char(char c)
{
    return isalnum((unsigned char)c) || c == '_';
}

/* Appends the value of the variable named name[0..len-1], if it is set. */
static void append_variable(Buffer *out, const char *name, size_t len)
{
    char *key = xrealloc(NULL, len + 1);
    const char *value;

    memcpy(key, name, len);
    key[len] = '\0';
    value = getenv(key);
    if (value != NULL)
        buffer_append(out, value, strlen(value));
    free(key);
}

/* Returns a newly allocated, expanded copy of word. */
static char *expand_word(const char *word, int last_status)
{
    Buffer out = { NULL, 0, 0 };
    const char *p = word;

    buffer_append(&out, "", 0);
    while (*p != '\0') {
        if (p[0] == '$' && p[1] == '?') {
            char num[16];
            int n = snprintf(num, sizeof num, "%d", last_status);
            buffer_append(&out, num, (size_t)n);
            p += 2;
        } else if (p[0] == '$' && is_name_start(p[1])) {
            const char *start = ++p;
            while (is_name_char(*p))
                p++;
            append_variable(&out, start, (size_t)(p - start));
        } else if (p[0] == '$' && p[1] == '{' && is_name_start(p[2])) {
            const char *start = p + 2, *end = start;
            while (is_name_char(*end))
                end++;
            if (*end == '}') {
                append_variable(&out, start, (size_t)(end - start));
                p = end + 1;
            } else {
                buffer_append(&out, p++, 1);    /* not valid: keep as text */
            }
        } else {
            buffer_append(&out, p++, 1);
        }
    }
    return out.data;
}

int expand_command(Command *cmd, int last_status)
{
    size_t i, kept = 0;

    /* A word that expands to nothing is removed, as Bash does. */
    for (i = 0; i < cmd->argc; i++) {
        char *word = expand_word(cmd->argv[i], last_status);
        free(cmd->argv[i]);
        if (word[0] == '\0')
            free(word);
        else
            cmd->argv[kept++] = word;
    }
    cmd->argc = kept;
    cmd->argv[kept] = NULL;

    for (i = 0; i < cmd->nassigns; i++) {
        char *value = expand_word(cmd->assigns[i].value, last_status);
        free(cmd->assigns[i].value);
        cmd->assigns[i].value = value;
    }

    for (i = 0; i < cmd->nredirs; i++) {
        char *path = expand_word(cmd->redirs[i].path, last_status);
        if (path[0] == '\0') {
            fprintf(stderr, "minishell: %s: ambiguous redirect\n",
                    cmd->redirs[i].path);
            free(path);
            return -1;
        }
        free(cmd->redirs[i].path);
        cmd->redirs[i].path = path;
    }
    return 0;
}
