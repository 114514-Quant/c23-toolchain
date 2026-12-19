// FEATURES: libc.sys_types.id_t libc.sys_wait.WEXITSTATUS
/* t07 — <sys/types.h> first, then <sys/wait.h>: the other inclusion order
 * for the id_t typedef pair.  The repeated typedefs must be identical
 * (C11 6.7/3 allows redefinition with the same type). */
#define _XOPEN_SOURCE 700   /* glibc hides id_t in strict ISO mode */
#include <sys/types.h>
#include <sys/wait.h>

id_t g_id;
pid_t g_pid;

int main(void) {
    if (_Generic(g_id, unsigned int: 0, default: 1))
        return 1;
    if (sizeof(id_t) != sizeof(unsigned int) || sizeof(id_t) != 4)
        return 2;
    if (_Generic(g_pid, int: 0, default: 1))
        return 3;
    g_pid = -1;                 /* pid_t keeps its signed range */
    if (g_pid != -1)
        return 4;
    if (WEXITSTATUS(0xff00) != 255 || !WIFCONTINUED(0xffff))
        return 5;
    return 0;
}
