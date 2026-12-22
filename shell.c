#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

/**
 * execute - Run a command in a child process.
 * @command: Executable name or path.
 * @line: Input buffer owned by the shell.
 * @name: Shell program name.
 * @number: Input line number.
 *
 * Return: Command exit status.
 */
static int execute(char *command, char *line, char *name,
		   unsigned long number)
{
	char *args[2];
	pid_t pid, result;
	int status, error;

	pid = fork();
	if (pid == -1)
	{
		perror(name);
		return (1);
	}
	if (pid == 0)
	{
		args[0] = command;
		args[1] = NULL;
		execve(command, args, environ);
		error = errno;
		if (error == ENOENT || error == ENOTDIR)
			fprintf(stderr, "%s: %lu: %s: not found\n",
				name, number, command);
		else
			fprintf(stderr, "%s: %lu: %s: %s\n",
				name, number, command, strerror(error));
		free(line);
		_exit(error == ENOENT || error == ENOTDIR ? 127 : 126);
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
 * main - Read and execute commands until end of input.
 * @argc: Argument count.
 * @argv: Argument vector.
 *
 * Return: Last command exit status or zero.
 */
int main(int argc, char **argv)
{
	char *line = NULL, *command;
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
		command = strtok(line, " \t\r\n");
		if (command != NULL)
			status = execute(command, line, argv[0], number);
	}
	free(line);
	return (status);
}
