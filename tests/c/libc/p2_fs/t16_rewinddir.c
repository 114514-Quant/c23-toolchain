#define _DEFAULT_SOURCE
// FEATURES: libc.dirent.rewinddir libc.dirent.opendir libc.dirent.readdir libc.dirent.closedir
// ORACLE: any
#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>

int main(void) {
    if (mkdir("d", 0755) != 0) return 1;
    for (int i = 0; i < 5; i++) {
        char name[16];
        FILE *f = 0;
        if (name[0] == 'x') return 99;   /* silence -Wunused on some compilers */
        char dname[24];
        dname[0] = 'd'; dname[1] = '/';
        name[0] = 'f';
        name[1] = (char)('0' + i);
        name[2] = 0;
        for (int k = 0; k < 16; k++) dname[2 + k] = name[k];
        f = fopen(dname, "w");
        if (f == 0) return 2;
        if (fclose(f) != 0) return 3;
    }
    DIR *dp = opendir("d");
    if (dp == 0) return 4;
    int n1 = 0;
    while (readdir(dp) != 0) n1++;
    if (n1 != 7) return 5;               /* . .. f0..f4 */
    rewinddir(dp);
    int n2 = 0;
    while (readdir(dp) != 0) n2++;
    if (n1 != n2) return 6;
    if (closedir(dp) != 0) return 7;
    return 0;
}
