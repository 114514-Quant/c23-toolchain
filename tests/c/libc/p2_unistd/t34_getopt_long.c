// FEATURES: libc.getopt.getopt_long libc.getopt.struct_option libc.getopt.no_argument libc.getopt.required_argument libc.getopt.optional_argument
// long options: exact match, =argument, separate argument, optional argument,
// unambiguous prefix, ambiguous prefix, flag-pointer form.
#define _GNU_SOURCE 1
#include <string.h>
#include <getopt.h>

static int flagvar;

int main(void) {
  static struct option longs[] = {
      {"alpha", no_argument, 0, 'a'},
      {"beta", required_argument, 0, 'b'},
      {"gamma", optional_argument, 0, 'g'},
      {0, 0, 0, 0},
  };

  /* exact match, no argument */
  char *a1[] = {"prog", "--alpha", 0};
  optind = 1;
  if (getopt_long(2, a1, "ab:g:", longs, 0) != 'a') return 1;
  if (getopt_long(2, a1, "ab:g:", longs, 0) != -1) return 2;

  /* --name=argument */
  char *a2[] = {"prog", "--beta=val", 0};
  optind = 1;
  if (getopt_long(2, a2, "ab:g:", longs, 0) != 'b') return 3;
  if (optarg == 0 || strcmp(optarg, "val") != 0) return 4;

  /* separate argument */
  char *a3[] = {"prog", "--beta", "val", 0};
  optind = 1;
  if (getopt_long(3, a3, "ab:g:", longs, 0) != 'b') return 5;
  if (optarg == 0 || strcmp(optarg, "val") != 0) return 6;

  /* optional argument with '=' */
  char *a4[] = {"prog", "--gamma=opt", 0};
  optind = 1;
  if (getopt_long(2, a4, "ab:g:", longs, 0) != 'g') return 5;
  if (optarg == 0 || strcmp(optarg, "opt") != 0) return 6;

  /* optional argument absent */
  char *a5[] = {"prog", "--gamma", 0};
  optind = 1;
  if (getopt_long(2, a5, "ab:g:", longs, 0) != 'g') return 7;
  if (optarg != 0) return 8;

  /* unambiguous prefix */
  char *a6[] = {"prog", "--alph", 0};
  optind = 1;
  if (getopt_long(2, a6, "ab:g:", longs, 0) != 'a') return 9;

  /* ambiguous prefix -> '?' */
  static struct option amb[] = {
      {"alpha", no_argument, 0, 'a'},
      {"alphabet", no_argument, 0, 'l'},
      {0, 0, 0, 0},
  };
  char *a7[] = {"prog", "--alp", 0};
  optind = 1;
  if (getopt_long(2, a7, "al", amb, 0) != '?') return 10;

  /* exact match wins over prefix ambiguity */
  char *a8[] = {"prog", "--alpha", 0};
  optind = 1;
  if (getopt_long(2, a8, "al", amb, 0) != 'a') return 11;

  /* flag-pointer form: returns 0 and sets *flag */
  static struct option fl[] = {
      {"zero", no_argument, 0, 0},
      {0, 0, 0, 0},
  };
  fl[0].flag = &flagvar;
  fl[0].val = 42;
  char *a9[] = {"prog", "--zero", 0};
  optind = 1;
  if (getopt_long(2, a9, "", fl, 0) != 0) return 12;
  if (flagvar != 42) return 13;
  return 0;
}
