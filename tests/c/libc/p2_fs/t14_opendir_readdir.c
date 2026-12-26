#define _DEFAULT_SOURCE
// FEATURES: libc.dirent.opendir libc.dirent.readdir libc.dirent.closedir libc.dirent.DIR libc.dirent.struct_dirent libc.dirent.DT_DIR libc.dirent.DT_REG
// ORACLE: any
#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>

static int seen_dot, seen_dotdot, seen_a, seen_b;

int main(void) {
    if (mkdir("d", 0755) != 0) return 1;
    FILE *f = fopen("d/a.txt", "w");
    if (f == 0) return 2;
    if (fclose(f) != 0) return 3;
    f = fopen("d/b.txt", "w");
    if (f == 0) return 4;
    if (fclose(f) != 0) return 5;

    DIR *dp = opendir("d");
    if (dp == 0) return 6;
    int n = 0;
    struct dirent *e;
    while ((e = readdir(dp)) != 0) {
        n++;
        if (n > 10) return 7;           /* runaway loop guard */
        if (strcmp(e->d_name, ".") == 0) {
            seen_dot = 1;
            if (e->d_type != DT_DIR) return 8;
        } else if (strcmp(e->d_name, "..") == 0) {
            seen_dotdot = 1;
            if (e->d_type != DT_DIR) return 9;
        } else if (strcmp(e->d_name, "a.txt") == 0) {
            seen_a = 1;
            if (e->d_type != DT_REG) return 10;
        } else if (strcmp(e->d_name, "b.txt") == 0) {
            seen_b = 1;
            if (e->d_type != DT_REG) return 11;
        } else {
            return 12;                   /* nothing else may appear */
        }
    }
    if (n != 4) return 13;               /* . .. a.txt b.txt */
    if (!seen_dot || !seen_dotdot || !seen_a || !seen_b) return 14;
    if (closedir(dp) != 0) return 15;
    return 0;
}
