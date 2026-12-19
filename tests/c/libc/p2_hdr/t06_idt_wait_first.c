// FEATURES: libc.sys_types.id_t libc.sys_wait.WEXITSTATUS
/* t06 — <sys/wait.h> FIRST, then <sys/types.h>: the inclusion order that
 * used to fail inside <sys/wait.h> itself, where `typedef int id_t` met
 * the `unsigned int` one repeated from <sys/types.h>.  Both headers must
 * agree on `unsigned int` (glibc), in either order. */
#define _XOPEN_SOURCE 700   /* glibc hides id_t in strict ISO mode */
#include <sys/wait.h>
#include <sys/types.h>

id_t g_id;
pid_t g_pid;

int main(void) {
    if (_Generic(g_id, unsigned int: 0, default: 1))
        return 1;
    if (sizeof(id_t) != sizeof(unsigned int) || sizeof(id_t) != 4)
        return 2;
    if (_Generic(g_pid, int: 0, default: 1))
        return 3;
    /* waitpid's pid_t parameter accepts an id_t value without a diagnostic */
    g_id = 12345;
    g_pid = (pid_t)g_id;
    if (g_pid != 12345)
        return 4;
    /* the wait status macros are the Linux/glibc formulas */
    if (WEXITSTATUS(0x0900) != 9 || WTERMSIG(0x0006) != 6)
        return 5;
    if (!WIFEXITED(0x0900) || !WIFSIGNALED(0x0006) || !WIFSTOPPED(0x067f))
        return 6;
    return 0;
}
