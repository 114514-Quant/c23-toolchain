// FEATURES: libc.string.strtok
// ORACLE: any
#include <string.h>

int main(void) {
    char b[] = "a,b,c";
    char *t;

    t = strtok(b, ",");
    if (t == NULL) return 1;
    if (t[0] != 'a' || t[1] != 0) return 2;    /* token is null-terminated */
    t = strtok(NULL, ",");
    if (t == NULL) return 3;
    if (t[0] != 'b' || t[1] != 0) return 4;
    t = strtok(NULL, ",");
    if (t == NULL) return 5;
    if (t[0] != 'c' || t[1] != 0) return 6;
    if (strtok(NULL, ",") != NULL) return 7;    /* exhausted */
    return 0;
}
