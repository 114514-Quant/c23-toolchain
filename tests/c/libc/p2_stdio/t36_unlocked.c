// FEATURES: libc.stdio_posix.flockfile libc.stdio_posix.funlockfile libc.stdio_posix.ftrylockfile libc.stdio_posix.getc_unlocked libc.stdio_posix.putc_unlocked
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <string.h>

int main(void) {
    FILE *f = fopen("t36.dat", "w+");
    if (f == NULL) return 1;

    flockfile(f);
    if (ftrylockfile(f) != 0) return 1;   /* single thread: always wins */
    for (int i = 0; i < 5; i++)
        if (putc_unlocked('a' + i, f) == EOF) return 2;
    funlockfile(f);

    if (fflush(f) != 0) return 3;
    rewind(f);
    flockfile(f);
    for (int i = 0; i < 5; i++)
        if (getc_unlocked(f) != 'a' + i) return 4;
    funlockfile(f);
    if (getc_unlocked(f) != EOF) return 5;
    fclose(f);

    /* getchar_unlocked reads stdin: rebind it to a regular file so the
     * test never depends on the harness's stdin. */
    FILE *in = fopen("t36in.dat", "w");
    if (in == NULL) return 6;
    if (fputs("xy", in) < 0) return 6;
    fclose(in);
    if (freopen("t36in.dat", "r", stdin) == NULL) return 6;
    if (getchar_unlocked() != 'x') return 7;
    if (getchar_unlocked() != 'y') return 7;
    if (getchar_unlocked() != EOF) return 8;

    /* putchar_unlocked writes stdout */
    if (putchar_unlocked('u') == EOF) return 9;
    if (putchar_unlocked('\n') == EOF) return 9;
    return 0;
}
