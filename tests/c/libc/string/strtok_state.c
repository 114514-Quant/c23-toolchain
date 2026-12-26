// FEATURES: libc.string.strtok
// ORACLE: any
#include <string.h>

int main(void) {
    char b[] = ",,a,,b,,";
    char *t;

    /* leading delimiters are skipped, runs of delimiters count as one */
    t = strtok(b, ",");
    if (t == NULL) return 1;
    if (t[0] != 'a' || t[1] != 0) return 2;
    t = strtok(NULL, ",");
    if (t == NULL) return 3;
    if (t[0] != 'b' || t[1] != 0) return 4;
    /* trailing delimiters produce no extra token */
    if (strtok(NULL, ",") != NULL) return 5;
    return 0;
}
