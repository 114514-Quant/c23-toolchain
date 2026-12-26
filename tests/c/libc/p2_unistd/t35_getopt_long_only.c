// FEATURES: libc.getopt.getopt_long_only libc.getopt.struct_option libc.getopt.no_argument libc.getopt.required_argument
// getopt_long_only(): "-name" is tried as a long option first, short options
// still work.
#define _GNU_SOURCE 1
#include <string.h>
#include <unistd.h>
#include <getopt.h>

int main(void) {
  static struct option longs[] = {
      {"alpha", no_argument, 0, 'a'},
      {"beta", required_argument, 0, 'b'},
      {0, 0, 0, 0},
  };

  /* single-dash long option */
  char *a1[] = {"prog", "-alpha", 0};
  optind = 1;
  if (getopt_long_only(2, a1, "ab:", longs, 0) != 'a') return 1;
  if (getopt_long_only(2, a1, "ab:", longs, 0) != -1) return 2;

  /* single-dash long option with separate argument */
  char *a2[] = {"prog", "-beta", "x", 0};
  optind = 1;
  if (getopt_long_only(3, a2, "ab:", longs, 0) != 'b') return 3;
  if (optarg == 0 || strcmp(optarg, "x") != 0) return 4;

  /* plain short options still parse */
  char *a3[] = {"prog", "-a", "-bx", 0};
  optind = 1;
  if (getopt_long_only(3, a3, "ab:", longs, 0) != 'a') return 5;
  if (getopt_long_only(3, a3, "ab:", longs, 0) != 'b') return 6;
  if (optarg == 0 || strcmp(optarg, "x") != 0) return 7;
  if (getopt_long_only(3, a3, "ab:", longs, 0) != -1) return 8;
  return 0;
}
