#include "minishell.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/wait.h>
#include <errno.h>

void *xcalloc(size_t n, size_t sz) {
    void *p = calloc(n, sz);
    if (!p) {
        perror("calloc");
        exit(1);
    }
    return p;
}

char *xstrdup(const char *s) {
    if (!s) return NULL;
    char *p = strdup(s);
    if (!p) {
        perror("strdup");
        exit(1);
    }
    return p;
}

void reap_background(void) {
    int status = 0;
    pid_t pid;

    // 종료된 자식 프로세스들을 non-blocking으로 모두 회수
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        if (WIFEXITED(status)) {
            printf("[bg done] pid=%d exit=%d\n", (int)pid, WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("[bg done] pid=%d sig=%d\n", (int)pid, WTERMSIG(status));
        } else {
            printf("[bg done] pid=%d\n", (int)pid);
        }
        fflush(stdout);
    }

    // pid == 0: 아직 종료된 애 없음
    // pid < 0: ECHILD 등 (무시)
    (void)errno;
}
