#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
// FEATURES: libc.unistd.getopt
// MODE: run
// EXIT: 0
// ORACLE: gcc
// PH2-FIX-LIBC-REV D1: getopt()'s argv permutation must keep the RELATIVE
// ORDER of the non-option operands (glibc: "p aa -x bb -y 2 cc" ends up as
// "p -x -y 2 aa bb cc" with optind 4).  The old implementation moved each
// non-option to the end one at a time, reversing the operand order.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

extern int getopt(int, char *const[], const char *);
extern char *optarg;
extern int optind;

int main(void) {
    char *av[8] = {"p", "aa", "-x", "bb", "-y", "2", "cc", NULL};
    int c1 = getopt(7, av, "xy:");
    if (c1 != 'x')
        return 1;
    int c2 = getopt(7, av, "xy:");
    if (c2 != 'y' || optarg == NULL || strcmp(optarg, "2") != 0)
        return 2;
    int c3 = getopt(7, av, "xy:");
    if (c3 != -1)
        return 3;
    /* options (with -y's argument) moved to the front, operands keep
     * their original relative order */
    if (optind != 4)
        return 4;
    if (strcmp(av[1], "-x") != 0 || strcmp(av[2], "-y") != 0 ||
        strcmp(av[3], "2") != 0)
        return 5;
    if (strcmp(av[4], "aa") != 0 || strcmp(av[5], "bb") != 0 ||
        strcmp(av[6], "cc") != 0)
        return 6;
    return 0;
}
