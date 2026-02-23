#include "minishell.h"
#include <string.h>
#include <unistd.h>
#include <stdio.h>

bool try_run_builtin(char **argv) {
    if (!argv || !argv[0]) return false;

    if (strcmp(argv[0], "cd") == 0) {
        const char *path = argv[1] ? argv[1] : getenv("HOME");
        if (!path) path = "/";
        if (chdir(path) != 0) perror("cd");
        return true;
    }
    return false;
}
