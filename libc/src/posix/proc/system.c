/* system.c — system(). lean-c23 PH2-POSIX-PROC.
 *
 * Runs `command` through /bin/sh -c with fork()+execve()+waitpid(), using
 * the raw system calls (there is no <unistd.h> in this phase). POSIX
 * 2.9.2 signal handling: while the child runs, the parent ignores SIGINT
 * and SIGQUIT (and the child inherits that ignore); if the parent had a
 * handler, the child resets both to SIG_DFL before exec. The return value
 * is the raw wait status (decode with the W* macros of <sys/wait.h>);
 * -1 when the child could not be created, and system(NULL) reports whether
 * a command processor is available.
 */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>
#include "../../internal/syscall.h"

#define _C23_SHELL "/bin/sh"
#define _C23_X_OK  1

int system(const char *command)
{
	struct sigaction ign, dfl, oldint, oldquit;
	int status = 0;
	long w, pid;

	if (command == NULL)
		return __syscall_ret(__syscall2(SYS_access, (long)_C23_SHELL,
		                                _C23_X_OK)) == 0;

	ign.sa_handler = SIG_IGN;
	sigemptyset(&ign.sa_mask);
	ign.sa_flags = 0;

	/* Parent: ignore SIGINT/SIGQUIT for the duration of the wait. */
	if (sigaction(SIGINT, &ign, &oldint) < 0)
		oldint.sa_handler = SIG_DFL;
	if (sigaction(SIGQUIT, &ign, &oldquit) < 0)
		oldquit.sa_handler = SIG_DFL;

	pid = __syscall0(SYS_fork);
	if (pid < 0) {
		sigaction(SIGINT, &oldint, NULL);
		sigaction(SIGQUIT, &oldquit, NULL);
		return -1;
	}
	if (pid == 0) {
		char *argv[4];
		/* Child: reset to SIG_DFL every signal the parent had a handler
		 * for (an inherited SIG_IGN stays ignored, per POSIX). */
		if (oldint.sa_handler != SIG_IGN) {
			dfl.sa_handler = SIG_DFL;
			sigemptyset(&dfl.sa_mask);
			dfl.sa_flags = 0;
			sigaction(SIGINT, &dfl, NULL);
		}
		if (oldquit.sa_handler != SIG_IGN) {
			dfl.sa_handler = SIG_DFL;
			sigemptyset(&dfl.sa_mask);
			dfl.sa_flags = 0;
			sigaction(SIGQUIT, &dfl, NULL);
		}
		argv[0] = (char *)"sh";
		argv[1] = (char *)"-c";
		argv[2] = (char *)command;
		argv[3] = (char *)0;
		__syscall3(SYS_execve, (long)_C23_SHELL, (long)argv, 0);
		_Exit(127); /* exec failed: the shell's "command not found" status */
	}

	do {
		w = __syscall4(SYS_wait4, pid, (long)&status, 0, 0);
	} while (w == -4L); /* -EINTR, raw syscall convention */

	sigaction(SIGINT, &oldint, NULL);
	sigaction(SIGQUIT, &oldquit, NULL);

	if (__syscall_ret(w) < 0)
		return -1;
	return status;
}
