#include "minishell.h"
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <stdio.h>
#include <signal.h>
#include <errno.h>

static void apply_redirections(const Command *c) {
    if (c->in_file) {
        int fd = open(c->in_file, O_RDONLY);
        if (fd < 0) { perror("open <"); _exit(127); }
        if (dup2(fd, STDIN_FILENO) < 0) { perror("dup2 <"); _exit(127); }
        close(fd);
    }

    if (c->out_file) {
        int flags = O_WRONLY | O_CREAT;
        flags |= c->append ? O_APPEND : O_TRUNC;

        int fd = open(c->out_file, flags, 0644);
        if (fd < 0) { perror("open >"); _exit(127); }
        if (dup2(fd, STDOUT_FILENO) < 0) { perror("dup2 >"); _exit(127); }
        close(fd);
    }
}

int exec_pipeline(const Pipeline *pl) {
    size_t n = pl->count;
    int prev_read = -1;

    pid_t *pids = xcalloc(n, sizeof(pid_t));
    pid_t pgid = 0;

    for (size_t i = 0; i < n; i++) {
        int pipefd[2] = {-1, -1};
        if (i + 1 < n) {
            if (pipe(pipefd) < 0) {
                perror("pipe");
                free(pids);
                return -1;
            }
        }

        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            free(pids);
            return -1;
        }

        if (pid == 0) {
            // child: Ctrl+C에 기본 동작(종료)하도록
            signal(SIGINT, SIG_DFL);

            // 프로세스 그룹 설정: 첫 프로세스 pid를 pgid로
            pid_t child_pgid = pgid;
            if (child_pgid == 0) child_pgid = getpid();
            setpgid(0, child_pgid);

            // pipe 연결
            if (prev_read != -1) {
                if (dup2(prev_read, STDIN_FILENO) < 0) { perror("dup2 prev"); _exit(127); }
            }
            if (i + 1 < n) {
                if (dup2(pipefd[1], STDOUT_FILENO) < 0) { perror("dup2 pipe"); _exit(127); }
            }

            // close fds
            if (prev_read != -1) close(prev_read);
            if (pipefd[0] != -1) close(pipefd[0]);
            if (pipefd[1] != -1) close(pipefd[1]);

            // redirections override pipe ends if specified
            apply_redirections(&pl->cmds[i]);

            execvp(pl->cmds[i].argv[0], pl->cmds[i].argv);
            perror("execvp");
            _exit(127);
        }

        // parent
        pids[i] = pid;

        if (pgid == 0) pgid = pid;

        // 부모도 setpgid 시도(레이스 방지)
        if (setpgid(pid, pgid) < 0) {
            // 이미 설정된 경우(EACCES 등) 무시 가능
        }

        if (prev_read != -1) close(prev_read);
        if (pipefd[1] != -1) close(pipefd[1]);
        prev_read = pipefd[0];
    }

    if (prev_read != -1) close(prev_read);

    // background면 기다리지 않고 바로 리턴
    if (pl->background) {
        printf("[bg] pgid=%d\n", (int)pgid);
        fflush(stdout);
        free(pids);
        return 0;
    }

    // foreground: 터미널 포그라운드를 파이프라인 그룹으로
    shell_set_foreground_pgid(pgid);

    int status = 0;
    int last_status = 0;
    for (size_t i = 0; i < n; i++) {
        if (waitpid(pids[i], &status, 0) > 0) {
            last_status = status;
        }
    }

    // 터미널 포그라운드를 쉘로 복구
    shell_restore_foreground();

    free(pids);

    if (WIFEXITED(last_status)) return WEXITSTATUS(last_status);
    if (WIFSIGNALED(last_status)) return 128 + WTERMSIG(last_status); // 쉘 관례
    return -1;
}
