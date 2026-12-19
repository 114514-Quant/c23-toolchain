#define _DEFAULT_SOURCE
// FEATURES: libc.dirent.scandir libc.dirent.opendir libc.dirent.readdir
// ORACLE: any
#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>
#include <stdlib.h>

static int sel_all(const struct dirent *e) {
    (void)e;
    return 1;
}

static int sel_none(const struct dirent *e) {
    (void)e;
    return 0;
}

int main(void) {
    if (mkdir("d", 0755) != 0) return 1;
    for (int i = 0; i < 30; i++) {
        char p[32];
        p[0] = 'd'; p[1] = '/'; p[2] = 0;
        /* three-digit-ish names, unsorted on purpose */
        unsigned v = (unsigned)(i * 7) % 30;
        p[2] = (char)('a' + (v % 26));
        p[3] = (char)('a' + ((v / 26) % 26));
        p[4] = (char)('0' + (i % 10));
        p[5] = 0;
        FILE *f = fopen(p, "w");
        if (f == 0) return 2;
        if (fclose(f) != 0) return 3;
    }
    struct dirent **list = 0;
    int n = scandir("d", &list, sel_all, 0);
    if (n != 32) return 4;               /* 30 files + . + .. */
    for (int i = 0; i < n; i++) free(list[i]);
    free(list);

    list = 0;
    n = scandir("d", &list, sel_none, 0);
    if (n != 0) return 5;
    /* POSIX leaves *namelist unspecified for an empty result: glibc sets it
     * to NULL, our implementation may return an allocated array.  Both are
     * acceptable; free(NULL) is a no-op, so just release it. */
    free(list);
    return 0;
}
