// FEATURES: libc.stdio.remove libc.stdio.fopen libc.stdio.fclose
// MODE: run
// remove() must unlink plain files and empty directories (via rmdir), and
// must fail for directories that are not empty and for missing paths.
#include <stdio.h>

#if defined(__GLIBC__)
#include <sys/stat.h>
static int mk(const char *p) {
    return mkdir(p, 0777);
}
#else
/* our libc has no <sys/stat.h>; mkdir is raw syscall 83 on x86_64 */
#define SYS_mkdir 83
static long __syscall2(long, long, long);
static long __syscall_ret(long);
static int mk(const char *p) {
    return __syscall_ret(__syscall2(SYS_mkdir, (long)p, 0777)) < 0 ? -1 : 0;
}
#endif

int main(void) {
    FILE *f;

    if (mk("p11_dir") != 0)
        return 1;
    if (remove("p11_dir") != 0) /* empty directory is removable */
        return 2;
    if (mk("p11_dir") != 0) /* and can be recreated afterwards */
        return 3;
    f = fopen("p11_dir/f", "w");
    if (!f)
        return 4;
    fputs("x", f);
    fclose(f);
    if (remove("p11_dir") == 0) /* not empty: must fail */
        return 5;
    if (remove("p11_dir/f") != 0) /* plain file still unlinks */
        return 6;
    if (remove("p11_dir") != 0)
        return 7;
    if (remove("p11_dir") == 0) /* now missing: must fail */
        return 8;
    if (remove("p11_missing") == 0)
        return 9;
    f = fopen("p11_file", "w");
    if (!f)
        return 10;
    fclose(f);
    if (remove("p11_file") != 0)
        return 11;
    return 0;
}
