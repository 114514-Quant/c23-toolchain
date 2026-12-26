// FEATURES: libc.string.strtok
// ORACLE: any
// C23 7.26.3.8: strtok skips leading delimiters, terminates the token,
// and returns NULL when no tokens remain.
#include <string.h>

int main(void) {
    char b[16];
    char *t;

    strcpy(b, ",,a,,b,,");
    t = strtok(b, ",");
    if (t == NULL || t[0] != 'a' || t[1] != 0) return 1;
    t = strtok(NULL, ",");
    if (t == NULL || t[0] != 'b') return 2;
    if (strtok(NULL, ",") != NULL) return 3; /* trailing delimiters */

    strcpy(b, "abc");
    t = strtok(b, ",");                      /* no delimiters present */
    if (t == NULL || t[0] != 'a' || t[1] != 'b' || t[2] != 'c') return 4;
    if (strtok(NULL, ",") != NULL) return 5;

    strcpy(b, ",,,");
    if (strtok(b, ",") != NULL) return 6;    /* only delimiters */
    return 0;
}
