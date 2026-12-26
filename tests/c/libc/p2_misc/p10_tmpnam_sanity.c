// FEATURES: libc.stdio.tmpnam libc.stdio.L_tmpnam
// MODE: run
// EXIT: 0
// Portable tmpnam contract: a usable name that does not exist, in both the
// NULL (internal buffer) and caller-buffer forms.
#include <stdio.h>
#include <string.h>

int main(void) {
    char b[L_tmpnam + 1];
    char *n = tmpnam(NULL);
    FILE *f;

    if (!n) return 1;
    if (strlen(n) >= L_tmpnam) return 2;
    if (n[0] == 0) return 3;
    f = fopen(n, "r");
    if (f) { /* the name must not be in use */
        fclose(f);
        remove(n);
        return 4;
    }
    if (tmpnam(b) != b) return 5;
    if (b[0] == 0) return 6;
    if (strcmp(n, b) == 0) return 7; /* successive names differ */
    return 0;
}
