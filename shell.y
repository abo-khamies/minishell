/*
 * shell.y - Bison grammar for one command line.
 *
 *   line     : NEWLINE | pipeline ['&'] NEWLINE
 *   pipeline : command | command '|' command
 *   command  : element+
 *   element  : WORD | ASSIGN WORD | ('<' | '>' | '>>') word
 *
 * The result is returned as a Pipeline through the 'result' parameter.
 * On a syntax error yyparse() returns non-zero and the %destructor rules
 * free everything that had been built so far.
 */
%code requires {
#include "command.h"
}

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "command.h"

int yylex(void);
static void yyerror(Pipeline **result, const char *msg);
%}

%define parse.error verbose
%parse-param { Pipeline **result }

%union {
    char *str;
    Command *cmd;
    Pipeline *pipeline;
    Element elem;
    int flag;
}

%token <str> WORD "word"
%token <str> ASSIGN "assignment"
%token PIPE "|"
%token LESS "<"
%token GREAT ">"
%token DGREAT ">>"
%token AMP "&"
%token NEWLINE "end of line"

%type <cmd> command
%type <pipeline> pipeline
%type <elem> element redirection
%type <str> filename
%type <flag> background

%destructor { free($$); } <str>
%destructor { command_free($$); } <cmd>
%destructor { pipeline_free($$); } <pipeline>
%destructor { free($$.text); free($$.value); } <elem>

%%

line
    : NEWLINE                       { *result = NULL; }
    | pipeline background NEWLINE   { $1->background = $2; *result = $1; }
    ;

pipeline
    : command                       { $$ = pipeline_new($1, NULL); }
    | command PIPE command          { $$ = pipeline_new($1, $3); }
    ;

background
    : %empty                        { $$ = 0; }
    | AMP                           { $$ = 1; }
    ;

command
    : element                       { $$ = command_new(); command_add($$, $1); }
    | command element               { $$ = $1; command_add($$, $2); }
    ;

element
    : WORD              { $$ = (Element){ ELEM_WORD, $1, NULL, REDIR_IN }; }
    | ASSIGN WORD       { $$ = (Element){ ELEM_ASSIGN, $1, $2, REDIR_IN }; }
    | redirection       { $$ = $1; }
    ;

redirection
    : LESS filename     { $$ = (Element){ ELEM_REDIR, $2, NULL, REDIR_IN }; }
    | GREAT filename    { $$ = (Element){ ELEM_REDIR, $2, NULL, REDIR_OUT }; }
    | DGREAT filename   { $$ = (Element){ ELEM_REDIR, $2, NULL, REDIR_APPEND }; }
    ;

/* A file name may itself contain '=', for example: > a=b */
filename
    : WORD              { $$ = $1; }
    | ASSIGN WORD       {
                            size_t len = strlen($1) + strlen($2) + 2;
                            $$ = xrealloc(NULL, len);
                            snprintf($$, len, "%s=%s", $1, $2);
                            free($1);
                            free($2);
                        }
    ;

%%

static void yyerror(Pipeline **result, const char *msg)
{
    (void)result;
    fprintf(stderr, "minishell: %s\n", msg);
}
