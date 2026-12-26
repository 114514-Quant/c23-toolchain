/* opts.c - driver: uniq and wc subcommands over an embedded corpus.
 *
 * Exercises the args parser with short clusters, attached and separate
 * option arguments, long options with "=", the "--" terminator, and
 * error paths (unknown option, missing argument).
 */
#include <stdio.h>
#include <string.h>

#include "aux/args.h"

// FEATURES: lang.prog.real-c11 lang.prog.multi-file lang.prog.text lang.std.c11-mode lang.decl.struct lang.decl.func-ptr lang.decl.array-declarator lang.stmt.switch lang.stmt.while lang.expr.pointer-arith lang.func.func-pointer-call
// FEATURES-END

// CFLAGS: -std=c11
// FILES: aux/args.c

static const char kCorpus[] =
    "alpha\n"
    "beta\n"
    "beta\n"
    "beta\n"
    "gamma\n"
    "alpha\n"
    "delta\n"
    "delta\n"
    "one two three\n"
    "one two\n"
    "the end\n";

/* ---- uniq: collapse repeated adjacent lines, optionally counted ----
 * skip compares lines from their Nth character on (0 = whole line). */

static void uniq(int count, int skip_arg) {
  size_t skip = (size_t)(skip_arg > 0 ? skip_arg : 0);
  const char *p = kCorpus;
  const char *run = "";
  size_t run_len = 0;
  int n = 0;
  while (*p) {
    const char *eol = strchr(p, '\n');
    size_t len = (size_t)(eol - p);
    size_t off = skip < len ? skip : len;
    const char *key = p + off;
    size_t key_len = len - off;
    if (run_len != key_len || strncmp(run, key, key_len) != 0) {
      if (run_len) {
        if (count)
          printf("%6d %.*s\n", n, (int)run_len, run);
        else
          printf("%.*s\n", (int)run_len, run);
      }
      run = key;
      run_len = key_len;
      n = 1;
    } else {
      n++;
    }
    p = eol + 1;
  }
  if (run_len) {
    if (count)
      printf("%6d %.*s\n", n, (int)run_len, run);
    else
      printf("%.*s\n", (int)run_len, run);
  }
}

/* ---- wc: count lines, words, bytes ---- */

static void wc(int want_l, int want_w, int want_c) {
  unsigned lines = 0, words = 0, bytes = 0;
  int in_word = 0;
  for (const char *p = kCorpus; *p; p++) {
    bytes++;
    if (*p == '\n')
      lines++;
    if (*p == ' ' || *p == '\n' || *p == '\t')
      in_word = 0;
    else if (!in_word) {
      in_word = 1;
      words++;
    }
  }
  if (want_l)
    printf("lines=%u ", lines);
  if (want_w)
    printf("words=%u ", words);
  if (want_c)
    printf("bytes=%u ", bytes);
  printf("\n");
}

static const struct argopt kUniqOpts[] = {
    {"count", 'c', ARG_NO_ARG, "prefix lines by count"},
    {"skip", 's', ARG_REQ_ARG, "skip first N fields (0..2)"},
    {NULL, 0, 0, NULL},
};

static const struct argopt kWcOpts[] = {
    {"lines", 'l', ARG_NO_ARG, "print line count"},
    {"words", 'w', ARG_NO_ARG, "print word count"},
    {"bytes", 'c', ARG_NO_ARG, "print byte count"},
    {NULL, 0, 0, NULL},
};

static const struct argopt kSubs[] = {
    {"uniq", 'u', ARG_NO_ARG, "collapse repeated lines"},
    {"wc", 'w', ARG_NO_ARG, "count lines/words/bytes"},
    {NULL, 0, 0, NULL},
};

static void run_uniq(int argc, char **argv) {
  int count = 0, skip = 0, ch;
  struct argstate st;
  args_init(&st, argc - 1, argv + 1);   /* skip the subcommand token */
  while ((ch = args_next(&st, kUniqOpts)) != ARG_DONE) {
    switch (ch) {
    case 'c':
      count = 1;
      break;
    case 's':
      skip = 0;
      for (const char *q = st.optarg; *q >= '0' && *q <= '9'; q++)
        skip = skip * 10 + (*q - '0');
      break;
    default:
      printf("uniq error: %s\n", st.err ? st.err : "?");
      return;
    }
  }
  printf("uniq count=%d skip=%d:\n", count, skip);
  uniq(count, skip);
}

static void run_wc(int argc, char **argv) {
  int l = 0, w = 0, c = 0, ch;
  struct argstate st;
  args_init(&st, argc - 1, argv + 1);   /* skip the subcommand token */
  while ((ch = args_next(&st, kWcOpts)) != ARG_DONE) {
    switch (ch) {
    case 'l':
      l = 1;
      break;
    case 'w':
      w = 1;
      break;
    case 'c':
      c = 1;
      break;
    default:
      printf("wc error: %s\n", st.err ? st.err : "?");
      return;
    }
  }
  if (!l && !w && !c)
    l = w = c = 1;
  printf("wc l=%d w=%d c=%d: ", l, w, c);
  wc(l, w, c);
}

int main(void) {
  char *a1[] = {"opts", "uniq", "-c"};
  char *a2[] = {"opts", "wc", "-lw"};
  char *a3[] = {"opts", "wc", "--lines", "--bytes"};
  char *a4[] = {"opts", "uniq", "-s", "1", "--count"};
  char *a5[] = {"opts", "uniq", "--skip=2", "-c"};
  char *a6[] = {"opts", "wc", "-x"};
  char *a7[] = {"opts", "uniq", "--skip"};
  char *a8[] = {"opts", "--", "-c"};

  run_uniq(2, a1);
  run_wc(3, a2);
  run_wc(4, a3);
  run_uniq(5, a4);
  run_uniq(5, a5);
  run_wc(3, a6);
  run_uniq(3, a7);

  /* subcommand lookup */
  {
    char *bogus[] = {"opts", "bogus"};
    printf("sub uniq=%d wc=%d bogus=%d\n", args_subcommand(kSubs, 2, a1),
           args_subcommand(kSubs, 2, a2), args_subcommand(kSubs, 2, bogus));
  }

  /* "--" terminator: -c becomes an operand, no options parsed. */
  {
    struct argstate st;
    args_init(&st, 3, a8);
    int ch = args_next(&st, kUniqOpts);
    printf("dashdash: ch=%d optind=%d\n", ch, st.optind);
  }


  return 0;
}
