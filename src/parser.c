#include "minishell.h"
#include <stdlib.h>
#include <string.h>

static void argv_push(char ***argv, size_t *n, size_t *cap, const char *w) {
    if (*n + 1 >= *cap) {
        *cap = (*cap == 0) ? 8 : (*cap * 2);
        *argv = realloc(*argv, (*cap) * sizeof(char*));
        if (!*argv) exit(1);
    }
    (*argv)[(*n)++] = xstrdup(w);
    (*argv)[*n] = NULL;
}

static void cmd_init(Command *c) {
    memset(c, 0, sizeof(*c));
}

int parse_tokens(const Token *toks, size_t n, Pipeline *out_pl) {
    Pipeline pl = {0};
    pl.cmds = xcalloc(1, sizeof(Command));
    pl.count = 1;
    cmd_init(&pl.cmds[0]);

    Command *cur = &pl.cmds[0];
    char **argv = NULL;
    size_t argv_n = 0, argv_cap = 0;

    for (size_t i = 0; i < n; i++) {
        TokenType t = toks[i].type;

        if (t == TOK_WORD) {
            argv_push(&argv, &argv_n, &argv_cap, toks[i].text);
            continue;
        }

        if (t == TOK_IN || t == TOK_OUT || t == TOK_APPEND) {
            if (i + 1 >= n || toks[i+1].type != TOK_WORD) {
                free_pipeline(&pl);
                return -1;
            }
            const char *fname = toks[i+1].text;
            if (t == TOK_IN) {
                free(cur->in_file);
                cur->in_file = xstrdup(fname);
            } else {
                free(cur->out_file);
                cur->out_file = xstrdup(fname);
                cur->append = (t == TOK_APPEND);
            }
            i++; // consume filename
            continue;
        }

        if (t == TOK_PIPE) {
            // finalize current argv
            cur->argv = argv;
            argv = NULL; argv_n = 0; argv_cap = 0;

            // new command
            pl.cmds = realloc(pl.cmds, (pl.count + 1) * sizeof(Command));
            if (!pl.cmds) exit(1);
            cmd_init(&pl.cmds[pl.count]);
            pl.count++;
            cur = &pl.cmds[pl.count - 1];
            continue;
        }
	
	if (t == TOK_BG) {
	    // & must be at end
	    if (i != n - 1) {
		free_pipeline(&pl);
		return -1;
	    }
	    pl.background = true;
	    continue;
	}

        // unknown
        free_pipeline(&pl);
        return -1;
    }

    cur->argv = argv;

    // validate: each command must have argv[0]
    for (size_t k = 0; k < pl.count; k++) {
        if (!pl.cmds[k].argv || !pl.cmds[k].argv[0]) {
            free_pipeline(&pl);
            return -1;
        }
    }

    *out_pl = pl;
    return 0;
}

void free_pipeline(Pipeline *pl) {
    if (!pl || !pl->cmds) return;
    for (size_t i = 0; i < pl->count; i++) {
        Command *c = &pl->cmds[i];
        if (c->argv) {
            for (size_t j = 0; c->argv[j]; j++) free(c->argv[j]);
            free(c->argv);
        }
        free(c->in_file);
        free(c->out_file);
    }
    free(pl->cmds);
    pl->cmds = NULL;
    pl->count = 0;
}
