#define _DEFAULT_SOURCE
// FEATURES: libc.sys_stat.S_IFMT libc.sys_stat.S_IFREG libc.sys_stat.S_IFDIR libc.sys_stat.S_ISREG libc.sys_stat.S_ISDIR libc.sys_stat.S_ISLNK libc.sys_stat.S_ISCHR libc.sys_stat.S_ISBLK libc.sys_stat.S_ISFIFO libc.sys_stat.S_ISSOCK
// ORACLE: any
#include <sys/stat.h>

/* Linux mode-type values, checked at compile time. */
_Static_assert(S_IFMT == 0170000, "S_IFMT");
_Static_assert(S_IFBLK == 0060000, "S_IFBLK");
_Static_assert(S_IFCHR == 0020000, "S_IFCHR");
_Static_assert(S_IFIFO == 0010000, "S_IFIFO");
_Static_assert(S_IFREG == 0100000, "S_IFREG");
_Static_assert(S_IFDIR == 0040000, "S_IFDIR");
_Static_assert(S_IFLNK == 0120000, "S_IFLNK");
_Static_assert(S_IFSOCK == 0140000, "S_IFSOCK");

int main(void) {
    /* each S_IS* macro accepts exactly its own type */
    if (!S_ISREG(S_IFREG)) return 1;
    if (!S_ISDIR(S_IFDIR)) return 2;
    if (!S_ISCHR(S_IFCHR)) return 3;
    if (!S_ISBLK(S_IFBLK)) return 4;
    if (!S_ISFIFO(S_IFIFO)) return 5;
    if (!S_ISLNK(S_IFLNK)) return 6;
    if (!S_ISSOCK(S_IFSOCK)) return 7;

    /* and rejects every other type */
    if (S_ISREG(S_IFDIR) || S_ISDIR(S_IFREG)) return 8;
    if (S_ISLNK(S_IFREG) || S_ISSOCK(S_IFCHR)) return 9;
    if (S_ISCHR(S_IFBLK) || S_ISFIFO(S_IFLNK)) return 10;

    /* permission bits keep their Linux values */
    _Static_assert(S_IRWXU == 00700, "S_IRWXU");
    _Static_assert(S_IRUSR == 00400, "S_IRUSR");
    _Static_assert(S_IWUSR == 00200, "S_IWUSR");
    _Static_assert(S_IXUSR == 00100, "S_IXUSR");
    _Static_assert(S_IRWXG == 00070, "S_IRWXG");
    _Static_assert(S_IRWXO == 00007, "S_IRWXO");
    _Static_assert(S_ISUID == 04000, "S_ISUID");
    _Static_assert(S_ISGID == 02000, "S_ISGID");
    return 0;
}
