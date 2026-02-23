#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <signal.h>
#include <sys/types.h>

#define C_RESET   "\x1b[0m"
#define C_BOLD    "\x1b[1m"
#define C_DIM     "\x1b[2m"

#define C_RED     "\x1b[31m"
#define C_GREEN   "\x1b[32m"
#define C_YELLOW  "\x1b[33m"
#define C_BLUE    "\x1b[34m"
#define C_MAGENTA "\x1b[35m"
#define C_CYAN    "\x1b[36m"
#define C_GRAY    "\x1b[90m"

typedef enum {
    TOK_WORD,
    TOK_PIPE,     // |
    TOK_IN,       // <
    TOK_OUT,      // >
    TOK_APPEND,
    TOK_BG,   // >>
} TokenType;

typedef struct {
    TokenType type;
    char *text;      // for TOK_WORD only
} Token;

typedef struct {
    char **argv;     // NULL-terminated
    char *in_file;   // for <
    char *out_file;  // for > or >>
    bool append;     // true if >>
} Command;

typedef struct {
    Command *cmds;
    size_t count;
    bool background;
} Pipeline;

// lexer
int lex_line(const char *line, Token **out_tokens, size_t *out_count);
void free_tokens(Token *toks, size_t n);

// parser
int parse_tokens(const Token *toks, size_t n, Pipeline *out_pl);
void free_pipeline(Pipeline *pl);

// exec
int exec_pipeline(const Pipeline *pl);

// builtin
bool try_run_builtin(char **argv);  // returns true if handled

// utils
char *xstrdup(const char *s);
void *xcalloc(size_t n, size_t sz);

// SIGINT 상태
extern volatile sig_atomic_t g_got_sigint;
extern volatile sig_atomic_t g_fg_pgid;

// job control
int shell_jobctl_init(void);
void setup_signal_handlers(void);
void shell_set_foreground_pgid(pid_t pgid);
void shell_restore_foreground(void);

void reap_background(void);
