# Simple Shell

A simple UNIX command interpreter written in C as part of the Holberton School curriculum.

## Features

- Interactive and non-interactive modes.
- Execution of external commands using execve.
- Support for commands with arguments.
- Executable lookup using PATH.
- Built-in commands: exit and env.
- Error handling and exit status reporting.
- End-of-file handling (Ctrl+D).

## Compilation

```bash
gcc -Wall -Werror -Wextra -pedantic -std=gnu89 *.c -o hsh
```

## Usage

Interactive mode:

```bash
./hsh
```

Non-interactive mode:

```bash
echo "ls -l" | ./hsh
```

## Built-in Commands

- `exit`: Exits the shell.
- `env`: Prints the current environment.

## Project Files

| File | Description |
| --- | --- |
| shell.c | Main loop, command parsing and execution |
| path.c | Executable lookup using PATH |
| builtins.c | Environment built-in |
| shell.h | Shared declarations |
| man_1_simple_shell | Manual page |
| AUTHORS | Project contributors |

## Limitations

This shell does not implement pipes, redirections, quoting,
variable expansion or advanced shell syntax.

## Manual

```bash
man ./man_1_simple_shell
```

## Authors

- Lina Alrashed
- Bader Alshehri
