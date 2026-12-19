#define _DEFAULT_SOURCE
// FEATURES: libc.dirent.scandir libc.dirent.alphasort libc.dirent.opendir
// ORACLE: any
#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>
#include <stdlib.h>

static int sel_txt(const struct dirent *e) {
    return strncmp(e->d_name, "t", 1) == 0;
}

int main(void) {
    if (mkdir("d", 0755) != 0) return 1;
    const char *names[] = {"t3", "t1", "z", "t2", "a"};
    for (int i = 0; i < 5; i++) {
        char p[32];
        p[0] = 'd'; p[1] = '/'; p[2] = 0;
        strcat(p, names[i]);
        FILE *f = fopen(p, "w");
        if (f == 0) return 2;
        if (fclose(f) != 0) return 3;
    }
    struct dirent **list = 0;
    int n = scandir("d", &list, sel_txt, alphasort);
    if (n < 0) return 4;
    if (n != 3) return 5;                /* t1 t2 t3 */
    if (strcmp(list[0]->d_name, "t1") != 0) return 6;
    if (strcmp(list[1]->d_name, "t2") != 0) return 7;
    if (strcmp(list[2]->d_name, "t3") != 0) return 8;
    for (int i = 0; i < n; i++) free(list[i]);
    free(list);

    /* no selector: every entry including . and .. */
    list = 0;
    n = scandir("d", &list, 0, alphasort);
    if (n != 7) return 9;                /* . .. a t1 t2 t3 z */
    if (strcmp(list[0]->d_name, ".") != 0) return 10;
    if (strcmp(list[1]->d_name, "..") != 0) return 11;
    if (strcmp(list[2]->d_name, "a") != 0) return 12;
    if (strcmp(list[6]->d_name, "z") != 0) return 13;
    for (int i = 0; i < n; i++) free(list[i]);
    free(list);
    return 0;
}
