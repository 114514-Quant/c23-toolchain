// FEATURES: libc.string.strdup
// ORACLE: any
// C23 7.26.3.3: strdup copies the string into a new object, including the
// terminating null; the copy is independent of the original.
#include <string.h>

int main(void) {
    char o[4] = "abc";
    char *p = strdup(o);

    if (p == NULL) return 1;
    if (p[0] != 'a' || p[1] != 'b' || p[2] != 'c' || p[3] != 0) return 2;
    o[0] = 'x';
    if (p[0] != 'a') return 3;               /* independent copy */
    {
        char *e = strdup("");
        if (e == NULL) return 4;
        if (e[0] != 0) return 5;
    }
    return 0;
}
