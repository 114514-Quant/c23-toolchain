// FEATURES: libc.string.strdup
// ORACLE: any
#include <string.h>

int main(void) {
    const char *s = "hello";
    char *d = strdup(s);

    if (d == NULL) return 1;
    if (d == s) return 2;                      /* a new object */
    if (strcmp(d, s) != 0) return 3;
    if (strlen(d) != 5) return 4;
    if (d[5] != 0) return 5;
    {
        char *e = strdup("");
        if (e == NULL) return 6;
        if (e[0] != 0) return 7;
    }
    return 0;
}
