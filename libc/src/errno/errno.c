/* errno.c — the thread-local errno object and the raw-syscall result
 * conversion. lean-c23 W2-LIBC-START; thread-local since PH2-LIBC-REENTRANT.
 *
 * errno.h (C23 7.5) expands `errno` to `(*__errno_location())`. Design
 * choice (documented for the phase-2 contract, docs/PHASE2.md §Threads):
 *
 * The compiler's `_Thread_local` is NOT used for errno. The libc archive is
 * built by build_libc.py with fixed flags and no `-ftls-model=local-exec`, so
 * with the current default (`LangOpts.tls` off) a `_Thread_local` object
 * would compile to a plain static shared by every thread — exactly what this
 * task must remove. Instead each thread's errno lives at a fixed offset in
 * its thread control block (TCB), which the startup code and pthread_create
 * already provide and zero-fill for every thread, with or without PT_TLS:
 *
 *   TCB layout (libc/src/thread/core/pthread_impl.h): the thread pointer TP
 *   equals the TCB address; the struct tcb fields occupy the first ~1104
 *   bytes and PTHREAD_TCB_SIZE (4096) is reserved in total, the remainder
 *   being padding "kept for future fields". errno sits at
 *   C23_TCB_ERRNO_OFFSET = 2048, safely beyond the current struct and inside
 *   the reserved area. The offset is part of the libc ABI: if the threads
 *   task ever formalises TCB field allocation, errno must keep this offset
 *   (or both sides move together).
 *
 * __errno_location therefore just adds the offset to __c23_tp() (the %fs:0
 * read of libc/arch/x86_64/tls.s). The TCB exists before main and before any
 * constructor runs (libc/src/process/start.c), so errno is usable everywhere.
 * A fresh thread's TCB is zeroed memory, so errno starts at 0 per thread.
 */
#include <errno.h>
#include "../internal/syscall.h"

/* Thread pointer (TCB address) of the calling thread; %fs:0 read implemented
 * in libc/arch/x86_64/tls.s (declared in pthread_impl.h, which is internal
 * to the threads module and not installed, so it is redeclared here). */
void *__c23_tp(void);

/* Offset of errno inside the TCB (see the design note above). */
#define C23_TCB_ERRNO_OFFSET 2048

int *__errno_location(void)
{
	return (int *)((char *)__c23_tp() + C23_TCB_ERRNO_OFFSET);
}

long __syscall_ret(long r)
{
	if ((unsigned long)r > (unsigned long)-4096L) { /* -errno in [-4095, -1] */
		errno = (int)-r;
		return -1L;
	}
	return r;
}
