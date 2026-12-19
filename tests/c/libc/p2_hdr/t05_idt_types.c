// FEATURES: libc.sys_types.id_t libc.sys_types.pid_t libc.sys_types.uid_t libc.sys_types.ssize_t
/* t05 — <sys/types.h> alone: id_t and the other POSIX types have the
 * x86-64 Linux kernel ABI types (glibc 2.39).  ORACLE: gcc — the expected
 * types/sizes are the glibc ones on this target. */
#define _XOPEN_SOURCE 700   /* glibc hides id_t/clock_t in strict ISO mode */
#include <sys/types.h>
#include <stddef.h>

/* id_t is `unsigned int` (glibc: getpriority(2) which, wait ids, ...). */
id_t g_id;
pid_t g_pid;
uid_t g_uid;
gid_t g_gid;
ssize_t g_ss;
off_t g_off;
mode_t g_mode;
dev_t g_dev;
ino_t g_ino;
time_t g_time;
clock_t g_clock;

int main(void) {
    if (_Generic(g_id, unsigned int: 0, default: 1))
        return 1;
    if (sizeof(id_t) != sizeof(unsigned int) || sizeof(id_t) != 4)
        return 2;
    if (_Generic(g_pid, int: 0, default: 1))
        return 3;
    if (_Generic(g_uid, unsigned int: 0, default: 1))
        return 4;
    if (_Generic(g_gid, unsigned int: 0, default: 1))
        return 5;
    if (_Generic(g_ss, long: 0, default: 1))
        return 6;
    if (_Generic(g_off, long: 0, default: 1))
        return 7;
    if (_Generic(g_mode, unsigned int: 0, default: 1))
        return 8;
    if (_Generic(g_dev, unsigned long: 0, default: 1))
        return 9;
    if (_Generic(g_ino, unsigned long: 0, default: 1))
        return 10;
    if (_Generic(g_time, long: 0, default: 1))
        return 11;
    if (_Generic(g_clock, long: 0, default: 1))
        return 12;
    /* the full unsigned range fits, and the value is preserved */
    g_id = 4294967295u;
    if (g_id != 4294967295u)
        return 13;
    return 0;
}
