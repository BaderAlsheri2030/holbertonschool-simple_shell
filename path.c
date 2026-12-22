#define _POSIX_C_SOURCE 200809L
#include "shell.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

extern char **environ;

/**
 * get_path - Find PATH in the environment.
 *
 * Return: PATH value or NULL if absent.
 */
static const char *get_path(void)
{
	size_t i;

	for (i = 0; environ != NULL && environ[i] != NULL; i++)
	{
		if (strncmp(environ[i], "PATH=", 5) == 0)
			return (environ[i] + 5);
	}
	return (NULL);
}

/**
 * executable - Check that a path is an executable regular file.
 * @path: Path to check.
 *
 * Return: 1 if executable, 0 otherwise.
 */
static int executable(const char *path)
{
	struct stat info;

	if (stat(path, &info) == -1)
		return (0);
	if (!S_ISREG(info.st_mode))
	{
		errno = EACCES;
		return (0);
	}
	return (access(path, X_OK) == 0);
}

/**
 * candidate - Build a command path.
 * @dir: Directory component.
 * @length: Length of directory component.
 * @command: Command name.
 *
 * Return: Allocated path or NULL on failure.
 */
static char *candidate(const char *dir, size_t length,
		       const char *command)
{
	size_t size = strlen(command);
	char *full;

	if (length > (size_t)-1 - size - 2)
	{
		errno = ENOMEM;
		return (NULL);
	}
	full = malloc(length + size + 2);
	if (full == NULL)
		return (NULL);
	memcpy(full, dir, length);
	if (length > 0 && dir[length - 1] != '/')
		full[length++] = '/';
	memcpy(full + length, command, size + 1);
	return (full);
}

/**
 * search_path - Look through each PATH directory.
 * @path: PATH value.
 * @command: Command name.
 *
 * Return: Allocated executable path or NULL on failure.
 */
static char *search_path(const char *path, const char *command)
{
	const char *end;
	size_t length;
	char *full;
	int error = ENOENT;

	while (1)
	{
		end = strchr(path, ':');
		length = end == NULL ? strlen(path) : (size_t)(end - path);
		full = candidate(path, length, command);
		if (full == NULL)
			return (NULL);
		if (executable(full))
			return (full);
		if (errno != ENOENT && errno != ENOTDIR)
			error = errno;
		free(full);
		if (end == NULL)
			break;
		path = end + 1;
	}
	errno = error;
	return (NULL);
}

/**
 * resolve_path - Locate a command before creating a child.
 * @command: Command name or path.
 *
 * Return: Allocated executable path or NULL on failure.
 */
char *resolve_path(const char *command)
{
	const char *path;

	if (strchr(command, '/') != NULL)
	{
		if (!executable(command))
			return (NULL);
		return (candidate("", 0, command));
	}
	path = get_path();
	if (path == NULL)
	{
		errno = ENOENT;
		return (NULL);
	}
	return (search_path(path, command));
}
