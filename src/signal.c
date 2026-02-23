#include "minishell.h"
#include <unistd.h>
#include <signal.h>
#include <termios.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>

volatile sig_atomic_t g_got_sigint = 0;
volatile sig_atomic_t g_fg_pgid = 0;

static int g_shell_terminal = -1;
static pid_t g_shell_pgid = -1;

static void sigint_handler(int signo) {
    (void)signo;
    g_got_sigint = 1;

    // 실행 중인 파이프라인(프로세스 그룹)이 있으면 그쪽에 SIGINT 전달
    if (g_fg_pgid > 0) {
        kill(-((pid_t)g_fg_pgid), SIGINT);
    }

    // 프롬프트 줄 정리
    const char nl = '\n';
    write(STDOUT_FILENO, &nl, 1);
}

int shell_jobctl_init(void) {
    g_shell_terminal = STDIN_FILENO;

    if (!isatty(g_shell_terminal)) {
        // 터미널이 아니면 job control 불가(리다이렉션 환경 등)
        g_shell_terminal = -1;
        return 0;
    }

    // 쉘을 자신의 프로세스 그룹 리더로 만들기
    g_shell_pgid = getpid();
    if (setpgid(0, g_shell_pgid) < 0) {
        // 이미 설정돼 있을 수도 있음
    }

    // 터미널 포그라운드를 쉘로 가져오기
    tcsetpgrp(g_shell_terminal, g_shell_pgid);

    // job control에서 흔히 무시하는 시그널들
    signal(SIGTTOU, SIG_IGN);
    signal(SIGTTIN, SIG_IGN);
    signal(SIGTSTP, SIG_IGN);

    return 0;
}

void setup_signal_handlers(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigint_handler;
    sigemptyset(&sa.sa_mask);

    // SA_RESTART를 안 켜서 getline이 EINTR로 깨어나게 함(프롬프트 복귀 쉬움)
    sa.sa_flags = 0;

    sigaction(SIGINT, &sa, NULL);
}

void shell_set_foreground_pgid(pid_t pgid) {
    g_fg_pgid = (sig_atomic_t)pgid;

    if (g_shell_terminal != -1) {
        tcsetpgrp(g_shell_terminal, pgid);
    }
}

void shell_restore_foreground(void) {
    if (g_shell_terminal != -1 && g_shell_pgid != -1) {
        tcsetpgrp(g_shell_terminal, g_shell_pgid);
    }
    g_fg_pgid = 0;
}
