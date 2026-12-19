// FEATURES: libc.stdio_posix.dprintf
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    char tpl[] = "t07XXXXXX";
    int fd = mkstemp(tpl);
    if (fd < 0) return 1;
    if (dprintf(fd, "%s-%d-%c\n", "mix", 42, 'Z') < 0) return 2;
    FILE *r = fopen(tpl, "r");
    if (r == NULL) return 4;
    char buf[64];
    if (fgets(buf, sizeof buf, r) == NULL) return 5;
    if (strcmp(buf, "mix-42-Z\n") != 0) return 6;
    remove(tpl);
    return 0;
}
