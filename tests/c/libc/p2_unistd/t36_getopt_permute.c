// FEATURES: libc.unistd.getopt libc.unistd.optind libc.unistd.optarg
// POSIX argv permutation: when getopt skips over a non-option argument it is
// moved to the end of argv; when getopt returns -1, optind points at the
// first operand and the operands keep their relative order.
#define _GNU_SOURCE 1
#include <string.h>
#include <unistd.h>

int main(void) {
  char *av[] = {"prog", "-a", "file", "-b", "x", 0};
  int ac = 5;
  optind = 1;
  if (getopt(ac, av, "ab:") != 'a') return 1;
  if (getopt(ac, av, "ab:") != 'b') return 2;
  if (optarg == 0 || strcmp(optarg, "x") != 0) return 3;
  if (getopt(ac, av, "ab:") != -1) return 4;
  if (optind != 4) return 5;
  if (strcmp(av[4], "file") != 0) return 6;
  if (strcmp(av[3], "x") != 0) return 7;
  return 0;
}
