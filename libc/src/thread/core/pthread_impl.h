/* pthread_impl.h — internal threads contract (PH2-PTHREAD-CORE).
 *
 * Shared between libc/src/thread/core/*.c and the startup code
 * (libc/src/process/start.c). Not installed into the sysroot.
 *
 * TCB layout (docs/PHASE2.md §TLS ABI): the thread pointer TP equals the
 * address of the thread control block; the first word of the TCB is TP itself
 * so that `mov %fs:0, %reg` yields TP. The PT_TLS image sits immediately
 * below TP (block starts at TP - round_up(memsz, align)).
 */
#ifndef _C23_PTHREAD_IMPL_H
#define _C23_PTHREAD_IMPL_H

#include <pthread.h>
#include <stddef.h>

/* Size reserved for the TCB inside every thread's mapping (the struct is much
 * smaller; the rest is padding, kept for future fields). */
#define PTHREAD_TCB_SIZE 4096UL

/* Default stack for threads created without an explicit stack size. */
#define PTHREAD_DEFAULT_STACK (2UL * 1024 * 1024)

struct tcb {
	struct tcb *self;              /* == TP (%fs:0) */
	volatile int tid;              /* kernel tid; 0 once the thread exited */
	int detached;                  /* 0 = joinable, 1 = detached */
	int is_main;                   /* the initial thread */
	void *(*start)(void *);
	void *start_arg;
	void *retval;
	void *tsd[PTHREAD_KEYS_MAX];   /* pthread_setspecific slots */
	void *stack_base;              /* child stack top (== map_base + stack_size) */
	size_t stack_size;
	void *map_base;                /* whole thread mapping (stack+TLS+TCB) */
	size_t map_size;
};

/* pthread_attr_t is `long __l[7]`: [0] = stack size (0 = default),
 * [1] = detach state (PTHREAD_CREATE_*). */
struct attr_view {
	size_t stacksize;
	long detach;
	long pad[5];
};

static inline struct tcb *tcb_of(pthread_t t) { return (struct tcb *)t; }

/* Current thread's TCB (reads %fs:0; implemented in libc/arch/x86_64/tls.s). */
struct tcb *__c23_tp(void);
/* arch_prctl(ARCH_SET_FS, tp) (libc/arch/x86_64/tls.s). */
int __set_thread_area(void *tp);
/* munmap(map, size) then SYS_exit(0) without touching the (unmapped) stack
 * (libc/arch/x86_64/clone.s). */
void __c23_unmapself(void *map, size_t size);
/* *tid = 0, futex-wake joiners, then SYS_exit(0) — register-only after the
 * store, so the joiner may munmap the stack as soon as it sees tid == 0. */
void __c23_die_joinable(volatile int *tid);

/* Destructor registered for `key` (pthread_key.c), or 0. */
void (*key_dtor(int key))(void *);

#endif /* !_C23_PTHREAD_IMPL_H */
