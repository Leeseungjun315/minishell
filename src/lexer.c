#include "minishell.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static void push(Token **toks, size_t *n, size_t *cap, Token tk) {
    if (*n >= *cap) {
        *cap = (*cap == 0) ? 16 : (*cap * 2);
        Token *newbuf = realloc(*toks, (*cap) * sizeof(Token));
        if (!newbuf) {
            perror("realloc");
            exit(1);
        }
        *toks = newbuf;
    }
    (*toks)[(*n)++] = tk;
}

int lex_line(const char *line, Token **out_tokens, size_t *out_count) {
    Token *toks = NULL;
    size_t n = 0, cap = 0;

    size_t i = 0;
    while (line[i]) {
        // 공백 건너뛰기
        while (isspace((unsigned char)line[i])) i++;
        if (!line[i]) break;

        // |
        if (line[i] == '|') {
            push(&toks, &n, &cap, (Token){ .type = TOK_PIPE, .text = NULL });
            i++;
            continue;
        }

        // &
        if (line[i] == '&') {
            push(&toks, &n, &cap, (Token){ .type = TOK_BG, .text = NULL });
            i++;
            continue;
        }

        // <
        if (line[i] == '<') {
            push(&toks, &n, &cap, (Token){ .type = TOK_IN, .text = NULL });
            i++;
            continue;
        }

        // >
        if (line[i] == '>') {
            if (line[i + 1] == '>') {
                push(&toks, &n, &cap, (Token){ .type = TOK_APPEND, .text = NULL });
                i += 2;
            } else {
                push(&toks, &n, &cap, (Token){ .type = TOK_OUT, .text = NULL });
                i++;
            }
            continue;
        }

        // WORD
        size_t start = i;
        while (line[i] &&
               !isspace((unsigned char)line[i]) &&
               line[i] != '|' &&
               line[i] != '<' &&
               line[i] != '>' &&
               line[i] != '&') {
            i++;
        }

        size_t len = i - start;
        char *w = (char *)malloc(len + 1);
        if (!w) {
            perror("malloc");
            free_tokens(toks, n);
            return -1;
        }

        memcpy(w, line + start, len);
        w[len] = '\0';

        push(&toks, &n, &cap, (Token){ .type = TOK_WORD, .text = w });
    }

    *out_tokens = toks;
    *out_count = n;
    return 0;
}

void free_tokens(Token *toks, size_t n) {
    if (!toks) return;

    for (size_t i = 0; i < n; i++) {
        if (toks[i].type == TOK_WORD) {
            free(toks[i].text);
        }
    }
    free(toks);
}
