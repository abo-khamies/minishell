# minishell (CSE233, Assignment 3)

## Build and run
Requirements: gcc, make, flex, bison (Ubuntu: `sudo apt install build-essential flex bison`).

    make            # builds ./minishell
    ./minishell     # start the shell; leave with exit or Ctrl-D
    make test       # runs tests/run_tests.sh
    make clean

## Files
| File | Purpose |
|------|---------|
| shell.l | Flex scanner |
| shell.y | Bison grammar, builds a `Pipeline` structure |
| command.c/.h | Command and pipeline structures |
| expand.c/.h | `$VAR` expansion |
| builtins.c/.h | cd, pwd, exit |
| executor.c/.h | fork, execvp, waitpid, redirection, pipe |
| main.c | Prompt, line reading, signals, main loop |

## Features
- External commands with arguments, found through `PATH` when the name has no `/`
- Built-ins: `cd [dir]` (no argument goes to `$HOME` with a notice), `pwd`, `exit [n]`
- `<`, `>`, `>>`, including on built-ins and inside a pipeline
- One pipeline: `cmd1 | cmd2`
- `$VAR`, plus `NAME=value` alone or before a command
- Error messages for unknown commands, failed `cd`, bad files and syntax errors
- Exit status: 127 not found, 126 not executable, 128+N killed by signal N, 2 syntax error

## Extra features
- Background execution with `&`
- `$?` and `${VAR}`
- Comments starting with `#`
- Ctrl-C stops the running command, not the shell

## Design notes
- The scanner reads `NAME=` as the `ASSIGN` token (the name plus the `=` operator),
  followed by a `WORD` for the value. After a command name it is joined back into
  an ordinary argument.
- The parser only builds structures; execution starts after a whole line is accepted.
- Input is read one byte at a time, so commands started by the shell can read the
  rest of a piped script.
- Variables set with `NAME=value` go straight into the environment, so child
  processes see them. (Bash would require `export`.)

## Known limitations
- No quoting or escaping: quotes and backslashes are ordinary characters.
- No globbing, `~`, `;`, `&&`, `||`, `2>` or here-documents.
- Only one pipe per line.
- An expanded value is not split into several words; a word that expands to nothing
  is removed.
- No job control (`jobs`, `fg`, `bg`). A finished background job is collected
  before the next prompt, without a message.
