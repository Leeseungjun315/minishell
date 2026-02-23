#include "minishell.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <errno.h>

typedef struct {
    const char *reset;
    const char *bold;
    const char *dim;
    const char *red;
    const char *green;
    const char *yellow;
    const char *blue;
    const char *cyan;
    const char *gray;
} Colors;

static Colors gC;

static Colors colors_enabled(void) {
    return (Colors){
        .reset  = "\x1b[0m",
        .bold   = "\x1b[1m",
        .dim    = "\x1b[2m",
        .red    = "\x1b[31m",
        .green  = "\x1b[32m",
        .yellow = "\x1b[33m",
        .blue   = "\x1b[34m",
        .cyan   = "\x1b[36m",
        .gray   = "\x1b[90m",
    };
}

static Colors colors_disabled(void) {
    return (Colors){
        .reset  = "",
        .bold   = "",
        .dim    = "",
        .red    = "",
        .green  = "",
        .yellow = "",
        .blue   = "",
        .cyan   = "",
        .gray   = "",
    };
}

static void init_colors(void) {
    // NO_COLOR set => disable colors
    // Also disable if stdout/stderr isn't a TTY (e.g. redirected to file/pipe)
    int no_color_env = (getenv("NO_COLOR") != NULL);
    int stdout_tty = isatty(STDOUT_FILENO);
    int stderr_tty = isatty(STDERR_FILENO);

    if (no_color_env || !stdout_tty || !stderr_tty) gC = colors_disabled();
    else gC = colors_enabled();
}

static void print_prompt(int last_code, int has_last) {
    char cwd[PATH_MAX];

    // status mark
    if (!has_last) {
        printf("%s?%s ", gC.yellow, gC.reset);
    } else if (last_code == 0) {
        printf("%s✔%s ", gC.green, gC.reset);
    } else {
        printf("%s✘(%d)%s ", gC.red, last_code, gC.reset);
    }

    if (!getcwd(cwd, sizeof(cwd))) {
        // fallback: [minish] >
        printf("%s[%s%s%sminish%s%s]%s %s> %s",
               gC.gray, gC.reset,
               gC.bold, gC.cyan, gC.reset,
               gC.gray, gC.reset,
               gC.bold, gC.green, gC.reset);
        fflush(stdout);
        return;
    }

    // [minish:/path] >
    printf("%s[%s"
           "%s%sminish%s"
           "%s:%s"
           "%s%s%s%s"
           "%s]%s "
           "%s%s> %s",
           gC.gray, gC.reset,
           gC.bold, gC.cyan, gC.reset,
           gC.gray, gC.reset,
           gC.bold, gC.blue, cwd, gC.reset,
           gC.gray, gC.reset,
           gC.bold, gC.green, gC.reset);

    fflush(stdout);
}

static void trim_newline(char *s) {
    size_t n = strlen(s);
    while (n && (s[n - 1] == '\n' || s[n - 1] == '\r')) s[--n] = 0;
}

static int is_blank(const char *s) {
    for (; *s; s++) {
        if (*s != ' ' && *s != '\t') return 0;
    }
    return 1;
}

int main(void) {
    // job control + SIGINT handler
    shell_jobctl_init();
    setup_signal_handlers();

    // colors (NO_COLOR + non-tty auto-off)
    init_colors();

    char *line = NULL;
    size_t cap = 0;

    int last_code = 0;
    int has_last = 0;

    while (1) {
        print_prompt(last_code, has_last);

        errno = 0;
        ssize_t r = getline(&line, &cap, stdin);
        if (r < 0) {
            if (errno == EINTR) {
                // Ctrl+C -> return to prompt (line buffer state reset)
                clearerr(stdin);
                continue;
            }
            break; // EOF or real error
        }

        trim_newline(line);
        if (is_blank(line)) continue;

        if (strcmp(line, "exit") == 0) break;

        Token *toks = NULL;
        size_t tn = 0;
        if (lex_line(line, &toks, &tn) != 0 || tn == 0) {
            free_tokens(toks, tn);
            last_code = 2;
            has_last = 1;
            continue;
        }

        Pipeline pl = (Pipeline){0};
        if (parse_tokens(toks, tn, &pl) != 0) {
            fprintf(stderr, "%sparse error%s\n", gC.red, gC.reset);
            free_tokens(toks, tn);
            last_code = 2;
            has_last = 1;
            continue;
        }

        if (pl.count == 1 && try_run_builtin(pl.cmds[0].argv)) {
            last_code = 0;
        } else {
            last_code = exec_pipeline(&pl);
        }
        has_last = 1;

        free_pipeline(&pl);
        free_tokens(toks, tn);
    }

    free(line);
    return 0;
}
