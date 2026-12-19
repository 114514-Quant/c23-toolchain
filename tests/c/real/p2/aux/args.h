/* args.h - a small getopt_long-style command line parser.
 *
 * Mirrors the classic getopt interface: args_next() returns one option
 * at a time, option arguments come back in state->optarg, and "--"
 * ends option processing.  Short options may cluster; a required
 * argument may be attached ("-n5"), separate ("-n 5"), or long-style
 * ("--name=5" / "--name 5").
 */
#ifndef ARGS_H
#define ARGS_H

enum { ARG_NO_ARG = 0, ARG_REQ_ARG = 1, ARG_DONE = -2, ARG_ERR = '?' };

struct argopt {
  const char *lname;           /* long name; NULL ends the table */
  char sname;                  /* short name; 0 = long only */
  int has_arg;                 /* ARG_NO_ARG or ARG_REQ_ARG */
  const char *doc;             /* one-line description */
};

struct argstate {
  int argc;
  char **argv;
  int next;                    /* next argv index to look at */
  int shortpos;                /* offset inside a clustered short group */
  const char *optarg;          /* argument of the returned option */
  const char *err;             /* error text, or NULL */
  int optind;                  /* index of first non-option at the end */
};

void args_init(struct argstate *s, int argc, char **argv);

/* Returns the short name of the next option, ARG_DONE when options are
 * exhausted (state->optind then points at the first operand), or '?'
 * with state->err set for unknown options / missing arguments. */
int args_next(struct argstate *s, const struct argopt *opts);

/* Find a subcommand name in argv[1]; returns its index or -1. */
int args_subcommand(const struct argopt *subs, int argc, char **argv);

#endif
