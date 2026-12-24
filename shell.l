/*
 * shell.l - Flex scanner: turns one command line into tokens.
 *
 * Tokens: WORD, PIPE, LESS, GREAT, DGREAT, AMP, ASSIGN, NEWLINE.
 *
 * An assignment such as NAME=value is split into ASSIGN (the name and the
 * '=') followed by a WORD (the value, which may be empty). The VALUE start
 * condition reads that value, so "A= ls" means "A is empty, run ls".
 */
%{
#include <string.h>

#include "command.h"
#include "parser.tab.h"
%}

%option noyywrap nounput noinput

%x VALUE

NAME      [A-Za-z_][A-Za-z0-9_]*
WORDCHAR  [^ \t\r\n|<>&]

%%

[ \t\r]+                { /* whitespace only separates tokens */ }
"#"[^\n]*               { /* comment: '#' at the start of a word */ }

{NAME}"="{WORDCHAR}*    {
                            /* Keep only NAME=, rescan the rest as the value. */
                            int name_len = (int)strcspn(yytext, "=");
                            yylval.str = xstrdup(yytext);
                            yylval.str[name_len] = '\0';
                            yyless(name_len + 1);
                            BEGIN(VALUE);
                            return ASSIGN;
                        }

<VALUE>{WORDCHAR}+      { BEGIN(INITIAL); yylval.str = xstrdup(yytext); return WORD; }
<VALUE>.|\n             {
                            /* Nothing after '=': the value is empty. */
                            yyless(0);
                            BEGIN(INITIAL);
                            yylval.str = xstrdup("");
                            return WORD;
                        }

"|"                     { return PIPE; }
"<"                     { return LESS; }
">>"                    { return DGREAT; }
">"                     { return GREAT; }
"&"                     { return AMP; }
\n                      { return NEWLINE; }

{WORDCHAR}+             { yylval.str = xstrdup(yytext); return WORD; }

%%
