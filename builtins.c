#include "shell.h"
#include <stdio.h>

extern char **environ;

/**
 * print_environment - Print the current environment.
 *
 * Return: 0 on success, 1 on failure.
 */
int print_environment(void)
{
	size_t i;

	for (i = 0; environ != NULL && environ[i] != NULL; i++)
	{
		if (printf("%s\n", environ[i]) < 0)
			return (1);
	}
	return (fflush(stdout) == EOF ? 1 : 0);
}
