/* args.c - getopt-style parser: short clusters, long names, "--". */
#include "args.h"

#include <string.h>

void args_init(struct argstate *s, int argc, char **argv) {
  s->argc = argc;
  s->argv = argv;
  s->next = 1;                 /* argv[0] is the program name */
  s->shortpos = 0;
  s->optarg = 0;
  s->err = 0;
  s->optind = argc;
}

static const struct argopt *find_short(const struct argopt *opts, char c) {
  for (; opts->lname; opts++)
    if (opts->sname == c)
      return opts;
  return 0;
}

static const struct argopt *find_long(const struct argopt *opts,
                                      const char *name, size_t len) {
  for (; opts->lname; opts++)
    if (strlen(opts->lname) == len && strncmp(opts->lname, name, len) == 0)
      return opts;
  return 0;
}

int args_next(struct argstate *s, const struct argopt *opts) {
  s->optarg = 0;
  s->err = 0;

  /* resume a clustered short group like "-abc" */
  if (s->shortpos > 0) {
    char *tok = s->argv[s->next - 1];
    const struct argopt *o = find_short(opts, tok[s->shortpos]);
    if (!o) {
      s->err = "invalid option";
      return ARG_ERR;
    }
    if (o->has_arg == ARG_REQ_ARG) {
      if (tok[s->shortpos + 1] != '\0') {
        s->optarg = tok + s->shortpos + 1;   /* attached: -n5 */
      } else if (s->next < s->argc) {
        s->optarg = s->argv[s->next++];      /* separate: -n 5 */
      } else {
        s->err = "option requires an argument";
        return ARG_ERR;
      }
      s->shortpos = 0;
      s->next++;
    } else {
      s->shortpos++;
      if (tok[s->shortpos] == '\0') {
        s->shortpos = 0;
        s->next++;
      }
    }
    return o->sname;
  }

  if (s->next >= s->argc) {
    s->optind = s->argc;
    return ARG_DONE;
  }

  char *tok = s->argv[s->next];
  if (tok[0] != '-' || tok[1] == '\0') {   /* operand or plain "-" */
    s->optind = s->next;
    return ARG_DONE;
  }
  if (tok[1] == '-' && tok[2] == '\0') {   /* "--" ends options */
    s->next++;
    s->optind = s->next;
    return ARG_DONE;
  }

  if (tok[1] == '-') {                     /* long option */
    const char *name = tok + 2;
    const char *eq = strchr(name, '=');
    size_t len = eq ? (size_t)(eq - name) : strlen(name);
    const struct argopt *o = find_long(opts, name, len);
    if (!o) {
      s->err = "unrecognized option";
      return ARG_ERR;
    }
    if (o->has_arg == ARG_REQ_ARG) {
      if (eq) {
        s->optarg = eq + 1;              /* --name=value */
      } else if (s->next + 1 < s->argc) {
        s->optarg = s->argv[++s->next];  /* --name value */
      } else {
        s->err = "option requires an argument";
        return ARG_ERR;
      }
    }
    s->next++;
    return o->sname;
  }

  /* short option, possibly starting a cluster */
  s->shortpos = 1;
  s->next++;
  return args_next(s, opts);
}

int args_subcommand(const struct argopt *subs, int argc, char **argv) {
  if (argc < 2)
    return -1;
  for (int i = 0; subs[i].lname; i++)
    if (strcmp(subs[i].lname, argv[1]) == 0)
      return i;
  return -1;
}
