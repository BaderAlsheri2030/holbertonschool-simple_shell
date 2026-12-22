#ifndef SHELL_H
#define SHELL_H

extern char **environ;

char *resolve_path(const char *command);
int print_environment(void);

#endif
