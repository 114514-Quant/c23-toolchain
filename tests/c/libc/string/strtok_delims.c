// FEATURES: libc.string.strtok
// ORACLE: any
#include <string.h>

int main(void) {
    char b[] = "a;b:c";
    char *t;

    /* the delimiter set may change between calls */
    t = strtok(b, ";");
    if (t == NULL || t[0] != 'a') return 1;
    t = strtok(NULL, ":");
    if (t == NULL || t[0] != 'b') return 2;
    t = strtok(NULL, ";");
    if (t == NULL || t[0] != 'c') return 3;
    /* a string of only delimiters yields no token */
    {
        char d[] = ";;;";
        if (strtok(d, ";") != NULL) return 4;
    }
    /* a string without delimiters is one whole token */
    {
        char e[] = "abc";
        t = strtok(e, ",");
        if (t == NULL || t[0] != 'a' || t[1] != 'b' || t[2] != 'c' || t[3] != 0) return 5;
        if (strtok(NULL, ",") != NULL) return 6;
    }
    return 0;
}
