/* signal.c — signal() and raise(). lean-c23 W2-LIBC-START; signal() rewired
 * onto sigaction() in PH2-POSIX-PROC.
 *
 * signal() now installs the handler through sigaction() with SA_RESTART
 * (BSD semantics, as glibc's signal()), so both entry points share the
 * kernel rt_sigaction path and the SA_RESTORER trampoline
 * (libc/arch/x86_64/sigrestorer.s). raise() is unchanged: SYS_tgkill to the
 * calling thread.
 */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stddef.h>
#include "sigaction_impl.h"

void (*signal(int sig, void (*handler)(int)))(int)
{
	struct sigaction act, old;

	act.sa_handler = handler;
	sigemptyset(&act.sa_mask);
	act.sa_flags = SA_RESTART;
	if (sigaction(sig, &act, &old) < 0)
		return SIG_ERR;
	return old.sa_handler;
}

int raise(int sig)
{
	long pid = __syscall0(SYS_getpid);
	long tid = __syscall0(SYS_gettid);

	return __syscall_ret(__syscall3(SYS_tgkill, pid, tid, sig)) < 0 ? -1 : 0;
}
