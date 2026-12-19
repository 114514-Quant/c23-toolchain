/* t11_system_status.c — PH2-REV-LIBC behavior pin (PH2-POSIX-PROC).
 *
 * system() must return the RAW wait status of the shell (glibc behavior):
 * "exit 3" -> 3<<8, a shell killed by SIGKILL -> low 7 bits = 9.
 * Also pins the wait-status macros' semantics on that raw value.
 */
// FEATURES: libc.stdlib.system
// MODE: run
// EXIT: 0
// ORACLE: gcc
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    int s1 = system("exit 3");
    if (s1 == -1)
        return 9;
    if ((s1 & 0x7f) != 0 || ((s1 >> 8) & 0xff) != 3)
        return 1; /* not a normal exit with status 3 */

    int s2 = system("kill -9 $$");
    if ((s2 & 0x7f) != 9)
        return 2; /* not death-by-SIGKILL */
    if ((s2 >> 8) & 0xff)
        return 3; /* signaled status must not look like an exit status */
    return 0;
}
