/* wait.h — POSIX <sys/wait.h>. lean-c23 PH2-POSIX-PROC.
 *
 * Status encoding is the Linux/glibc wait status: bits 0-6 the terminating
 * signal (bit 7 the core-dump flag), bits 8-15 the exit status, and the
 * stopped/continued forms detected by the low byte being 0x7f / the whole
 * 16-bit value being 0xffff. wait()/waitpid() are thin wrappers over
 * SYS_wait4 (libc/src/posix/proc/wait.c).
 */
#ifndef __C23_SYS_WAIT_H
#define __C23_SYS_WAIT_H

#include <bits/features.h>
#if __C23_POSIX_VISIBLE

#ifdef __cplusplus
extern "C" {
#endif

#ifndef __C23_PID_T_DEFINED
#define __C23_PID_T_DEFINED
typedef int pid_t;
#endif
/* id_t is unsigned in the kernel ABI (getpriority(2) which id, and glibc's
 * <sys/types.h>); <sys/types.h> repeats the same typedef. */
#ifndef __C23_ID_T_DEFINED
#define __C23_ID_T_DEFINED
typedef unsigned int id_t;
#endif

/* waitpid() options. */
#define WNOHANG    1  /* return 0 instead of blocking when nothing to reap */
#define WUNTRACED  2  /* also report stopped children                      */
#define WCONTINUED 8  /* also report continued children                    */

/* Wait status macros (glibc/Linux formulas). */
#define WEXITSTATUS(s)  (((s) & 0xff00) >> 8)
#define WTERMSIG(s)     ((s) & 0x7f)
#define WSTOPSIG(s)     (((s) & 0xff00) >> 8)
#define WIFEXITED(s)    (((s) & 0x7f) == 0)
#define WIFSIGNALED(s)  (((signed char)(((s) & 0x7f) + 1) >> 1) > 0)
#define WIFSTOPPED(s)   (((s) & 0xff) == 0x7f)
#define WIFCONTINUED(s) ((s) == 0xffff)

/* Waits for a child to change state; wait(status) is waitpid(-1, status, 0).
 * Returns the child pid, 0 with WNOHANG when nothing is ready, or -1 on
 * failure (no child left: ECHILD). */
pid_t wait(int *status);
pid_t waitpid(pid_t pid, int *status, int options);

#ifdef __cplusplus
}
#endif

#endif /* __C23_POSIX_VISIBLE */
#endif /* !__C23_SYS_WAIT_H */
