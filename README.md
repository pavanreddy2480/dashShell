# DashShell

A small Unix shell written in C++20. It reads commands with GNU Readline, runs built-in commands itself, and starts everything else with `fork` and `execvp`. It handles quoting, pipes, I/O redirection, background jobs, command history, tab completion, and Ctrl-C / Ctrl-Z for foreground processes.

```
     _           _
  __| | __ _ ___| |__
 / _` |/ _` / __| '_ \
| (_| | (_| \__ \ | | |
 \__,_|\__,_|___/_| |_|
```

> **Platform:** macOS and Linux. `pinfo` uses `libproc` on macOS and `/proc` on Linux.

## Features

- **Prompt** in the form `user@host:path > `, where the directory the shell was started from shows as `~`.
- **Built-in commands:** `cd`, `pwd`, `echo`, `ls`, `pinfo`, `search`, `history`, `exit`.
- **External commands** run through `execvp`, so anything on your `PATH` works.
- **Background jobs:** end a command with `&` and the shell prints its PID and returns to the prompt. This works for pipelines too.
- **Pipes:** chain any number of commands with `|`. Built-ins work inside a pipeline too.
- **Redirection:** `<` for input, `>` to overwrite output, `>>` to append. Works for built-ins and external commands.
- **Quoting:** `'...'`, `"..."` and `\` keep spaces and special characters in an argument.
- **Command lists:** run several commands in one line, separated by `;`.
- **History:** the last 20 commands are saved to `.myshell_history` and reloaded on start. Up and down arrows walk through them.
- **Tab completion:** the first word of each command completes against built-ins and programs on `PATH`; later words complete against file paths.
- **Signals:** Ctrl-C interrupts and Ctrl-Z stops the foreground job (the whole pipeline); background jobs are left alone. At an empty prompt, Ctrl-C just clears the line. Ctrl-D exits.

## Requirements

- A C++20 compiler (`g++` or Clang)
- GNU Readline:

  ```sh
  brew install readline            # macOS
  sudo apt install libreadline-dev # Debian / Ubuntu
  ```

## Build and run

```sh
make          # builds bin/myshell
make run      # builds, then starts the shell
make test     # builds, then runs the regression tests (needs python3)
make clean    # removes obj/ and bin/
```

Or start the binary directly:

```sh
./bin/myshell
```

On macOS the Makefile finds Homebrew's Readline on both Apple Silicon and Intel. If yours lives elsewhere, run `make READLINE_PREFIX=/path/to/readline`.

## Usage

### Built-in commands

| Command | What it does |
| --- | --- |
| `cd [dir]` | Change directory. No argument or `~` goes to `$HOME`; `-` goes back to the previous directory. |
| `pwd` | Print the current directory. |
| `echo [args...]` | Print the arguments separated by spaces. |
| `ls [-a] [-l] [paths...]` | List files, sorted by name. `-a` includes hidden files and `-l` shows permissions, links, owner, group, size and modified time. Flags can be combined (`-la`). |
| `pinfo [pid]` | Show a process's PID, status (`+` marks the foreground group), resident memory and executable path. With no PID it describes the shell itself. |
| `search <name>` | Recursively look for a file or folder named `<name>` under the current directory. Prints `True` or `False`. |
| `history [n]` | Show the last `n` commands (10 by default, up to 20 are kept). |
| `exit` | Quit the shell. |

### Examples

```sh
# Pipes and redirection
cat notes.txt | grep todo | wc -l
sort < names.txt > sorted.txt
echo "one more line" >> log.txt

# Several commands on one line
cd src ; ls -l ; cd -

# Background job
sleep 30 &

# Process info for a given PID
pinfo 28540
```

`pinfo` output looks like this:

```
pid -- 28540
Process Status -- Running+
memory -- 999424 bytes (Resident Memory)
Executable Path -- ~/code/IIIT/AOS/AS-2/bin/myshell
```

## Project structure

```
dashShell/
├── Makefile          # Build rules (also moves stray .cpp/.h files into src/ and lib/)
├── lib/              # Headers
├── src/
│   ├── shell.cpp     # Entry point: banner, Readline loop, runs each parsed job
│   ├── parser.cpp    # Turns a line into jobs: quotes, ';', '&', '|', <, >, >>
│   ├── commands.cpp  # Built-ins: cd, pwd, echo, history, exit, and dispatch to ls/pinfo/search
│   ├── pipes.cpp     # Forks the processes of a job and connects them with pipes
│   ├── fg.cpp        # Job control: process groups, terminal ownership, waiting, execvp
│   ├── io.cpp        # Input/output redirection
│   ├── ls.cpp        # The ls built-in
│   ├── pinfo.cpp     # The pinfo built-in (libproc on macOS, /proc on Linux)
│   ├── search.cpp    # The recursive search built-in
│   ├── auto.cpp      # Tab completion for commands and file names
│   ├── signals.cpp   # Ctrl-C handling for the shell itself
│   └── user.cpp      # Builds the user@host:path prompt
└── test/
    ├── run_tests.py  # Regression tests (make test)
    └── preShell.cpp  # Early single-file prototype of the shell
```

Build output goes to `obj/` (object files) and `bin/myshell` (the executable).

## How it works

1. `shell.cpp` prints the prompt and reads a line with Readline, saving it to history.
2. `Parser` splits the line into jobs. A job is one or more commands joined by `|`, with any redirections, and a flag for a trailing `&`. A malformed line is reported and nothing is run.
3. A lone built-in runs inside the shell, so that `cd` and `exit` take effect. `IO` redirects the shell's own stdin/stdout for it and restores them afterwards.
4. Everything else goes to `Pipes`, which forks one child per command, connects them with `pipe` and `dup2`, and calls `execvp` (or runs the built-in in the child).
5. Each job gets its own process group. The shell gives a foreground job the terminal with `tcsetpgrp`, so the kernel sends Ctrl-C and Ctrl-Z to that job only, and takes the terminal back when the job exits or stops.

## Limitations

- No variables (`$HOME`), wildcards (`*.txt`), `&&`/`||` or numbered redirections (`2>`).
- There are no `jobs`, `fg` or `bg` commands to manage background or stopped processes. A process stopped with Ctrl-Z can be resumed in the background with `kill -CONT <pid>`.
