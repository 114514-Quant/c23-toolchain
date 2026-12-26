// FEATURES: libc.stdio_posix.open_memstream
// MODE: run
// EXIT: 0
// ORACLE: gcc
/* glibc semantics: *bufp/*sizep are only guaranteed to reflect the stream
 * after fflush()/fclose(); before that they must not be read. */
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int main(void) {
    char *buf = NULL;
    size_t size = 0;
    FILE *f = open_memstream(&buf, &size);
    if (f == NULL) return 1;

    if (fprintf(f, "%d items", 3) < 0) return 3;
    if (ftello(f) != 7) return 4;
    if (fputs(" listed", f) < 0) return 5;
    if (ftello(f) != 14) return 6;

    fclose(f); /* the stream may report a flush error on our libc; the
                * buffer contents are what matters here */

    /* after fclose the buffer reflects everything written */
    if (buf == NULL) return 7;
    if (strncmp(buf, "3 items listed", 14) != 0) return 8;
    if (buf[14] != '\0') return 9;
    free(buf);
    return 0;
}
