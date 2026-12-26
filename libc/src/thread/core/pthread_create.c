/* pthread_create.c — thread creation, joining, detaching and exit
 * (PH2-PTHREAD-CORE, ELEC-517).
 *
 * Each thread gets one anonymous mapping laid out as
 *   [ stack (stack_size) ][ TLS block (round_up(tls_memsz, tls_align)) ][ TCB ]
 * The thread pointer (TCB address) is installed with CLONE_SETTLS, so the
 * child starts with %fs already pointing at its TCB. The child stack top is
 * map_base + stack_size (16-byte aligned).
 *
 * Exit paths (POSIX semantics for pthread_exit in the main thread):
 *  - the terminating thread decrements the live-thread count; the thread
 *    that takes it to 0 is the last one and exits the whole process with
 *    exit(0) (atexit handlers run, stdio is flushed), whatever thread it is.
 *  - main thread with other threads still alive: only the main thread ends
 *    (SYS_exit, not the whole process); its stack stays mapped and the
 *    process exits with status 0 when the last remaining thread terminates.
 *  - joinable thread: SYS_exit only.  The kernel clears tcb->tid
 *    (CLONE_CHILD_CLEARTID) once the thread no longer touches its stack and
 *    wakes the joiner (shared futex), which then reads retval and munmaps
 *    the mapping.  The joiner must not be released earlier (FIX-P2-MAN52).
 *  - detached thread: set_tid_address(0) so the kernel's cleartid store
 *    cannot hit a reused address, then __c23_unmapself() (munmap +
 *    SYS_exit, register-only after the munmap).
 */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>
#include "../../internal/syscall.h"
#include "../../internal/atomic.h"
#include "../../internal/thread.h"
#include "pthread_impl.h"

/* Number of threads ever created besides the main thread. */
volatile int __c23_threads_started;

/* Currently live threads, including the main thread (hence the initial 1).
 * Incremented by pthread_create BEFORE the clone, so a child can never
 * observe a count that does not include itself; decremented when a thread
 * terminates (return from the start routine or pthread_exit). The thread
 * that takes the count to 0 is the last one and exits the whole process. */
static volatile int __c23_live_threads = 1;

/* TLS segment description, filled in by the startup code from the auxiliary
 * vector (AT_PHDR/AT_PHNUM); all zero while the executable has no PT_TLS. */
unsigned long __c23_tls_memsz;
unsigned long __c23_tls_filesz;
unsigned long __c23_tls_align = 16;
const void *__c23_tls_image;

/* mmap anonymous: PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS. */
#define _C23_PROT_RW  3
#define _C23_MAP_ANON 0x22 /* MAP_PRIVATE (0x02) | MAP_ANONYMOUS (0x20) */

/* CLONE_VM|CLONE_FS|CLONE_FILES|CLONE_SIGHAND|CLONE_THREAD|CLONE_SYSVSEM|
 * CLONE_SETTLS|CLONE_PARENT_SETTID|CLONE_CHILD_CLEARTID|CLONE_CHILD_SETTID */
#define _C23_CLONE_FLAGS 0x13d0f00L

long __clone(void *(*fn)(void *), void *arg, void *stack_top, long flags,
             volatile int *ptid, void *tls, volatile int *ctid);

static size_t round_up(size_t v, size_t a)
{
	return (v + a - 1) & ~(a - 1);
}

int pthread_create(pthread_t *restrict thread, const pthread_attr_t *restrict attr,
                   void *(*start_routine)(void *), void *restrict arg)
{
	const struct attr_view *av = (const struct attr_view *)attr;
	size_t stack = (av && av->stacksize) ? av->stacksize : PTHREAD_DEFAULT_STACK;
	if (stack < PTHREAD_STACK_MIN)
		stack = PTHREAD_STACK_MIN;
	stack = round_up(stack, 16);

	size_t align = __c23_tls_align > 16 ? __c23_tls_align : 16;
	size_t tls_block = round_up(__c23_tls_memsz, align);
	/* The linker computes TLS offsets against tls_size =
	 * round_up(p_memsz, p_align) — the distance from the start of the TLS
	 * template to the TCB — so the initializer image must be copied to
	 * TCB - tls_size, even when the block is padded further for the TCB's
	 * 16-byte alignment. */
	size_t tls_size = round_up(__c23_tls_memsz, __c23_tls_align);
	size_t map_size = stack + tls_block + PTHREAD_TCB_SIZE;

	long map = __syscall6(SYS_mmap, 0, (long)map_size, _C23_PROT_RW,
	                      _C23_MAP_ANON, -1, 0);
	if (map < 0 && map > -4096L)
		return ENOMEM;

	struct tcb *tcb = (struct tcb *)(map + (long)stack + (long)tls_block);
	tcb->self = tcb;
	tcb->tid = 0;
	tcb->detached = (av && av->detach == PTHREAD_CREATE_DETACHED) ? 1 : 0;
	tcb->is_main = 0;
	tcb->start = start_routine;
	tcb->start_arg = arg;
	tcb->retval = 0;
	tcb->stack_base = (void *)(map + (long)stack);
	tcb->stack_size = stack;
	tcb->map_base = (void *)map;
	tcb->map_size = map_size;

	/* Copy the initializer image (.tdata) into the child's TLS block; the
	 * rest of the block (.tbss and padding) is already zero from the
	 * anonymous mmap. */
	if (__c23_tls_filesz)
		memcpy((char *)tcb - (long)tls_size, __c23_tls_image, __c23_tls_filesz);

	/* Count the thread before it can run: if the clone succeeded the child
	 * may terminate immediately, and its decrement must never overtake our
	 * increment (otherwise the child would think it is the last thread). */
	__a_fetch_add(&__c23_live_threads, 1);
	long tid = __clone(start_routine, arg, tcb->stack_base, _C23_CLONE_FLAGS,
	                   &tcb->tid, tcb, &tcb->tid);
	if (tid < 0 && tid > -4096L) {
		__a_fetch_add(&__c23_live_threads, -1);
		__syscall2(SYS_munmap, map, (long)map_size);
		return -tid == ENOMEM ? ENOMEM : EAGAIN;
	}
	__a_fetch_add(&__c23_threads_started, 1);
	*thread = (pthread_t)tcb;
	return 0;
}

int pthread_join(pthread_t thread, void **retval)
{
	struct tcb *tcb = tcb_of(thread);
	if (!thread)
		return ESRCH;
	if (thread == (pthread_t)__c23_tp())
		return EDEADLK;
	if (tcb->detached)
		return EINVAL;
	/* Wait for the KERNEL to clear the tid (CLONE_CHILD_CLEARTID), which it
	 * does only after the thread has stopped touching its stack and TCB.
	 * The kernel wakes that address with a shared (non-private) FUTEX_WAKE,
	 * so the wait must be shared too (a private waiter is never woken by
	 * it).  Only then may the mapping be unmapped: releasing the joiner any
	 * earlier lets a later pthread_create reuse the address, and the
	 * kernel's deferred clear then zeroes the NEW thread's tid. */
	int tid;
	while ((tid = __a_load(&tcb->tid)))
		__syscall4(SYS_futex, (long)&tcb->tid, 0 /* FUTEX_WAIT, shared */, tid, 0);
	if (retval)
		*retval = tcb->retval;
	__syscall2(SYS_munmap, (long)tcb->map_base, (long)tcb->map_size);
	return 0;
}

int pthread_detach(pthread_t thread)
{
	struct tcb *tcb = tcb_of(thread);
	if (__a_cas(&tcb->detached, 0, 1) != 0)
		return EINVAL;
	/* Known limitation: if the thread exits between its own detached check
	 * and this tid check, the mapping leaks (no crash, no double free). */
	if (__a_load(&tcb->tid) == 0)
		__syscall2(SYS_munmap, (long)tcb->map_base, (long)tcb->map_size);
	return 0;
}

_Noreturn void pthread_exit(void *retval)
{
	struct tcb *tcb = __c23_tp();
	tcb->retval = retval;

	/* Run the thread-specific-data destructors, up to
	 * PTHREAD_DESTRUCTOR_ITERATIONS rounds (C23/POSIX). A destructor may
	 * re-set its own key's value to get another round. */
	for (int round = 0; round < PTHREAD_DESTRUCTOR_ITERATIONS; round++) {
		int ran = 0;
		for (int i = 0; i < PTHREAD_KEYS_MAX; i++) {
			void *v = tcb->tsd[i];
			if (v && key_dtor(i)) {
				tcb->tsd[i] = 0;
				key_dtor(i)(v);
				ran = 1;
			}
		}
		if (!ran)
			break;
	}

	/* POSIX: the process exits with status 0 when the LAST thread
	 * terminates (pthread_exit's retval is the thread's join value, not the
	 * process exit status). The thread that takes the live count to 0
	 * exits the whole process, so atexit handlers run and stdio is
	 * flushed. */
	if (__a_fetch_add(&__c23_live_threads, -1) == 1)
		exit(0);
	if (tcb->is_main) {
		/* Other threads are still running: end only this thread
		 * (SYS_exit, not the whole process). The main stack stays
		 * mapped; the process exits when the last thread terminates. */
		for (;;)
			__syscall1(SYS_exit, 0);
	}
	if (tcb->detached) {
		/* stop the kernel's CLONE_CHILD_CLEARTID store: after the munmap
		 * that address may already belong to a new thread's mapping */
		__syscall1(SYS_set_tid_address, 0);
		__c23_unmapself(tcb->map_base, tcb->map_size);
	}
	/* joinable: just exit; the kernel clears tcb->tid and wakes the
	 * joiner once this thread no longer uses its stack */
	for (;;)
		__syscall1(SYS_exit, 0);
}

int __c23_gettid(void)
{
	return __c23_tp()->tid;
}

pthread_t pthread_self(void)
{
	return (pthread_t)__c23_tp();
}

int pthread_equal(pthread_t t1, pthread_t t2)
{
	return t1 == t2;
}
