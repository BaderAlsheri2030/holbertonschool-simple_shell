#define _POSIX_C_SOURCE 200809L
#include "shell.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/**
 * command_error - Display a command error.
 * @name: Shell program name.
 * @number: Input line number.
 * @command: Command name.
 * @error: Error number.
 *
 * Return: Appropriate exit status.
 */
static int command_error(char *name, unsigned long number,
			 char *command, int error)
{
	if (error == ENOENT || error == ENOTDIR)
	{
		fprintf(stderr, "%s: %lu: %s: not found\n",
			name, number, command);
		return (127);
	}
	fprintf(stderr, "%s: %lu: %s: %s\n",
		name, number, command, strerror(error));
	return (error == ENOMEM ? 1 : 126);
}

/**
 * execute - Run a command in a child process.
 * @path: Resolved executable path.
 * @args: Command and argument vector.
 * @line: Input buffer owned by the shell.
 * @name: Shell program name.
 * @number: Input line number.
 *
 * Return: Command exit status.
 */
static int execute(char *path, char **args, char *line, char *name,
		   unsigned long number)
{
	pid_t pid, result;
	int status;

	pid = fork();
	if (pid == -1)
	{
		perror(name);
		return (1);
	}
	if (pid == 0)
	{
		execve(path, args, environ);
		status = command_error(name, number, args[0], errno);
		free(path);
		free(args);
		free(line);
		_exit(status);
	}
	do {
		result = waitpid(pid, &status, 0);
	} while (result == -1 && errno == EINTR);
	if (result == -1)
	{
		perror(name);
		return (1);
	}
	if (WIFEXITED(status))
		return (WEXITSTATUS(status));
	if (WIFSIGNALED(status))
		return (128 + WTERMSIG(status));
	return (1);
}

/**
 * split_line - Split input into a null-terminated argument vector.
 * @line: Writable input buffer.
 *
 * Return: Allocated argument vector or NULL on failure.
 */
static char **split_line(char *line)
{
	char *cursor = line, *token;
	char **args;
	size_t count = 0, i = 0;
	int in_word = 0;

	while (*cursor)
	{
		if (*cursor == ' ' || *cursor == '\t' ||
		    *cursor == '\r' || *cursor == '\n')
			in_word = 0;
		else if (!in_word)
		{
			count++;
			in_word = 1;
		}
		cursor++;
	}
	if (count >= (size_t)-1 / sizeof(*args))
	{
		errno = ENOMEM;
		return (NULL);
	}
	args = malloc((count + 1) * sizeof(*args));
	if (args == NULL)
		return (NULL);
	token = strtok(line, " \t\r\n");
	while (token != NULL)
	{
		args[i++] = token;
		token = strtok(NULL, " \t\r\n");
	}
	args[i] = NULL;
	return (args);
}

/**
 * handle_line - Parse and execute a single input line.
 * @line: Input buffer.
 * @name: Shell program name.
 * @number: Input line number.
 * @status: Previous exit status.
 *
 * Return: Updated exit status.
 */
static int handle_line(char *line, char *name,
		       unsigned long number, int status)
{
	char **args = split_line(line);
	char *path;

	if (args == NULL)
	{
		perror(name);
		return (1);
	}
	if (args[0] != NULL)
	{
		if (strcmp(args[0], "exit") == 0)
		{
			free(args);
			free(line);
			exit(status);
		}
		if (strcmp(args[0], "env") == 0)
		{
			status = print_environment();
			free(args);
			return (status);
		}
		path = resolve_path(args[0]);
		if (path == NULL)
			status = command_error(name, number, args[0], errno);
		else
		{
			status = execute(path, args, line, name, number);
			free(path);
		}
	}
	free(args);
	return (status);
}

/**
 * main - Read and execute commands until end of input.
 * @argc: Argument count.
 * @argv: Argument vector.
 *
 * Return: Last command exit status or zero.
 */
int main(int argc, char **argv)
{
	char *line = NULL;
	size_t capacity = 0;
	unsigned long number = 0;
	int status = 0, interactive = isatty(STDIN_FILENO);

	(void)argc;
	while (1)
	{
		if (interactive && write(STDOUT_FILENO, "($) ", 4) != 4)
		{
			status = 1;
			break;
		}
		errno = 0;
		if (getline(&line, &capacity, stdin) == -1)
		{
			if (errno != 0)
			{
				perror(argv[0]);
				status = 1;
			}
			if (interactive)
				write(STDOUT_FILENO, "\n", 1);
			break;
		}
		number++;
		status = handle_line(line, argv[0], number, status);
	}
	free(line);
	return (status);
}
