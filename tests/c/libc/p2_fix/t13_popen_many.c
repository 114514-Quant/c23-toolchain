#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
// FEATURES: libc.stdio_posix.popen libc.stdio_posix.pclose
// MODE: run
// EXIT: 0
// ORACLE: gcc
// PH2-FIX-LIBC-REV D9: there is no fixed concurrent-popen limit — more
// than 8 popen() streams can be open at the same time.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N 10

int main(void) {
    FILE *fps[N];
    int i;

    for (i = 0; i < 10; i++) {
        fps[i] = popen("echo hi", "r");
        if (fps[i] == NULL)
            return 1;
    }
    for (i = 0; i < 10; i++) {
        char line[32];
        if (fgets(line, sizeof line, fps[i]) == NULL)
            return 2;
        if (strcmp(line, "hi\n") != 0)
            return 3;
        int st = pclose(fps[i]);
        if (st != 0)
            return 4;
    }
    return 0;
}
