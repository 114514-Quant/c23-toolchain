// FEATURES: libc.stdlib_posix.setenv
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdlib.h>
#include <string.h>

extern char **environ;

int main(void) {
    if (setenv("T23_X", "1", 1) != 0) return 1;
    if (setenv("T23_Y", "2", 1) != 0) return 2;

    int seenx = 0, seeny = 0, count = 0;
    for (char **e = environ; *e != NULL; e++) {
        count++;
        if (strncmp(*e, "T23_X=", 6) == 0) seenx = 1;
        if (strncmp(*e, "T23_Y=", 6) == 0) seeny = 1;
    }
    if (!seenx || !seeny) return 3;
    if (count < 2) return 4;
    return 0;
}
