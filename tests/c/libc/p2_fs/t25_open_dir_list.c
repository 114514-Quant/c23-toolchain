#define _DEFAULT_SOURCE
// FEATURES: libc.dirent.opendir libc.dirent.readdir libc.dirent.closedir libc.dirent.DT_DIR
// ORACLE: any
#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>

int main(void) {
    /* nested directories: readdir from the top sees the subdir with DT_DIR */
    if (mkdir("top", 0755) != 0) return 1;
    if (mkdir("top/sub", 0755) != 0) return 2;
    FILE *f = fopen("top/file.txt", "w");
    if (f == 0) return 3;
    if (fclose(f) != 0) return 4;

    DIR *d = opendir("top");
    if (d == 0) return 5;
    int ndir = 0, nreg = 0, nother = 0;
    struct dirent *e;
    while ((e = readdir(d)) != 0) {
        if (e->d_type == DT_DIR) ndir++;
        else if (e->d_type == DT_REG) nreg++;
        else nother++;
    }
    if (closedir(d) != 0) return 6;
    if (ndir != 3) return 7;             /* . .. sub */
    if (nreg != 1) return 8;             /* file.txt */
    if (nother != 0) return 9;
    return 0;
}
