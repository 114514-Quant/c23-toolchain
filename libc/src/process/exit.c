/* exit.c — program termination. lean-c23 W2-LIBC-START; abort() rewritten to
 * the C23/POSIX SIGABRT semantics in PH2-POSIX-PROC.
 *
 * exit() runs the atexit handlers in reverse registration order, flushes all
 * open streams via __c23_flush_all() (provided by the stdio task; weak no-op
 * until that module exists) and terminates. quick_exit()/at_quick_exit() run
 * their own handler list without flushing. _Exit() terminates immediately.
 *
 * abort() (C23 7.24.4.1, POSIX 2.4.2): the process must die by SIGABRT even
 * when the signal is blocked or ignored. abort() unblocks SIGABRT, raises
 * it; if a handler returns, the disposition is reset to SIG_DFL and the
 * signal is raised again, which the kernel answers with signal death
 * (observed as exit status 128 + SIGABRT = 134 by a shell, or as death by
 * signal -SIGABRT by waitpid/WTERMSIG).
 */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdlib.h>
#include "../internal/syscall.h"
#include "../internal/stdio_impl.h"

#define _C23_ATEXIT_MAX 32
#define _C23_ABORT_STATUS 134 /* 128 + SIGABRT */

typedef void (*atexit_fn)(void);

static atexit_fn atexit_funcs[_C23_ATEXIT_MAX];
static int atexit_count;
static atexit_fn quick_funcs[_C23_ATEXIT_MAX];
static int quick_count;

int atexit(void (*func)(void))
{
	if (atexit_count >= _C23_ATEXIT_MAX)
		return -1;
	atexit_funcs[atexit_count++] = func;
	return 0;
}

int at_quick_exit(void (*func)(void))
{
	if (quick_count >= _C23_ATEXIT_MAX)
		return -1;
	quick_funcs[quick_count++] = func;
	return 0;
}

/* Flushes every open stream; defined in libc/src/stdio/stdio.c (no weak symbols in the toolchain). */
int __c23_flush_all(void);

_Noreturn void exit(int status)
{
	while (atexit_count > 0)
		atexit_funcs[--atexit_count]();
	__c23_flush_all();
	_Exit(status);
}

_Noreturn void quick_exit(int status)
{
	while (quick_count > 0)
		quick_funcs[--quick_count]();
	_Exit(status);
}

_Noreturn void _Exit(int status)
{
	for (;;)
		__syscall1(SYS_exit_group, status);
}

_Noreturn void abort(void)
{
	/* C23 7.24.4.1 / glibc: unblock SIGABRT and raise it. A user handler
	 * may run; when it returns (or the signal was ignored), reset the
	 * disposition to SIG_DFL and raise again — the second raise always
	 * terminates the process by signal. */
	sigset_t unblock;
	struct sigaction sa_dfl;

	__c23_flush_all();
	sigemptyset(&unblock);
	sigaddset(&unblock, SIGABRT);
	sigprocmask(SIG_UNBLOCK, &unblock, (sigset_t *)0);
	raise(SIGABRT);

	sa_dfl.sa_handler = SIG_DFL;
	sigemptyset(&sa_dfl.sa_mask);
	sa_dfl.sa_flags = 0;
	sigaction(SIGABRT, &sa_dfl, (struct sigaction *)0);
	raise(SIGABRT);

	/* Unreachable while the kernel honours SIG_DFL; kept as a last resort. */
	_Exit(_C23_ABORT_STATUS);
}
