#define _DEFAULT_SOURCE
// FEATURES: libc.dirent.DT_UNKNOWN libc.dirent.DT_REG libc.dirent.DT_DIR libc.dirent.DT_LNK
// ORACLE: any
#include <dirent.h>

/* Linux d_type values, checked at compile time. */
_Static_assert(DT_UNKNOWN == 0, "DT_UNKNOWN");
_Static_assert(DT_FIFO == 1, "DT_FIFO");
_Static_assert(DT_CHR == 2, "DT_CHR");
_Static_assert(DT_DIR == 4, "DT_DIR");
_Static_assert(DT_BLK == 6, "DT_BLK");
_Static_assert(DT_REG == 8, "DT_REG");
_Static_assert(DT_LNK == 10, "DT_LNK");
_Static_assert(DT_SOCK == 12, "DT_SOCK");

int main(void) {
    /* struct dirent carries the documented members */
    struct dirent d;
    d.d_ino = 1;
    d.d_off = 2;
    d.d_reclen = (unsigned short)sizeof(struct dirent);
    d.d_type = DT_REG;
    d.d_name[0] = 'n';
    d.d_name[1] = 0;
    if (d.d_ino != 1 || d.d_type != DT_REG) return 1;
    if (d.d_reclen < sizeof d.d_name) return 2;
    return 0;
}
