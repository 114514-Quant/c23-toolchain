/* t08_getopt_permute.c — PH2-REV-LIBC defect repro (PH2-POSIX-UNISTD).
 *
 * getopt()'s argv permutation must keep the RELATIVE ORDER of the
 * non-option operands (glibc: "prog foo -x -y 1 bar" ends up as
 * "prog -x -y 1 foo bar" with optind 4).  The implementation in
 * libc/src/posix/unistd/getopt.c moves each non-option to the end one at
 * a time and stops as soon as no option follows, so the operands come out
 * reversed ("bar" before "foo").
 */
// FEATURES: libc.unistd.getopt
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int getopt(int, char *const[], const char *);
extern char *optarg;
extern int optind;

int main(void) {
    char *av[7] = {"p", "foo", "-x", "-y", "1", "bar", NULL};
    int c1 = getopt(6, av, "xy:");
    if (c1 != 'x')
        return 1;
    int c2 = getopt(6, av, "xy:");
    if (c2 != 'y' || optarg == NULL || strcmp(optarg, "1") != 0)
        return 2;
    int c3 = getopt(6, av, "xy:");
    if (c3 != -1)
        return 3;
    /* after permutation: options moved to the front, optind at "foo" */
    if (optind != 4)
        return 4;
    if (strcmp(av[1], "-x") != 0 || strcmp(av[2], "-y") != 0 ||
        strcmp(av[3], "1") != 0)
        return 5;
    if (strcmp(av[4], "foo") != 0 || strcmp(av[5], "bar") != 0)
        return 6;
    return 0;
}
