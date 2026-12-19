// FEATURES: libc.unistd.getopt libc.unistd.optarg libc.unistd.optind libc.unistd.opterr libc.unistd.optopt
// POSIX short-option parsing: flags, option arguments, missing/unknown options.
#define _GNU_SOURCE 1
#include <string.h>
#include <unistd.h>

int main(void) {
  char *av[] = {"prog", "-a", "-b", "val", "-c", 0};
  int ac = 5;
  opterr = 0;
  optind = 1;
  if (getopt(ac, av, "ab:c") != 'a') return 1;
  if (getopt(ac, av, "ab:c") != 'b') return 2;
  if (optarg == 0 || strcmp(optarg, "val") != 0) return 3;
  if (getopt(ac, av, "ab:c") != 'c') return 4;
  if (getopt(ac, av, "ab:c") != -1) return 5;
  if (optind != ac) return 6;

  /* missing option argument: '?' with optopt set */
  char *av2[] = {"prog", "-b", 0};
  optind = 1;
  if (getopt(2, av2, "ab:c") != '?') return 7;
  if (optopt != 'b') return 8;

  /* unknown option: '?' with optopt set */
  char *av3[] = {"prog", "-z", 0};
  optind = 1;
  if (getopt(2, av3, "ab:c") != '?') return 9;
  if (optopt != 'z') return 10;

  /* attached argument: -bval */
  char *av4[] = {"prog", "-bval", 0};
  optind = 1;
  if (getopt(2, av4, "ab:c") != 'b') return 11;
  if (optarg == 0 || strcmp(optarg, "val") != 0) return 12;
  if (getopt(2, av4, "ab:c") != -1) return 13;

  /* clustered flags: -ac */
  char *av5[] = {"prog", "-ac", 0};
  optind = 1;
  if (getopt(2, av5, "ab:c") != 'a') return 14;
  if (getopt(2, av5, "ab:c") != 'c') return 15;
  if (getopt(2, av5, "ab:c") != -1) return 16;
  return 0;
}
