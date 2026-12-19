/* LOCKED (Leader-owned, phase 2 / ELEC-500): atomic primitives for the C library, implemented in
 * libc/arch/x86_64/atomic.s with hand-encoded instructions (so the libc does not depend on compiler
 * atomics or on assembler support for lock/xchg/cmpxchg). All are sequentially consistent.
 * Used by the threads, futex and reentrancy code (pthread mutexes, once, malloc/stdio locks). */
#ifndef _C23_ATOMIC_INTERNAL_H
#define _C23_ATOMIC_INTERNAL_H

/* compare-and-swap: if *p == expected then *p = desired; returns the previous value of *p */
int __a_cas(volatile int *p, int expected, int desired);
long __a_cas_l(volatile long *p, long expected, long desired);
/* exchange: *p = v; returns the previous value */
int __a_swap(volatile int *p, int v);
long __a_swap_l(volatile long *p, long v);
/* fetch-and-add: *p += v; returns the previous value */
int __a_fetch_add(volatile int *p, int v);
long __a_fetch_add_l(volatile long *p, long v);
/* sequentially consistent store */
void __a_store(volatile int *p, int v);
void __a_store_l(volatile long *p, long v);
/* full memory barrier (mfence) and spin-loop hint (pause) */
void __a_barrier(void);
void __a_spin(void);

#define __a_cas_p(p, e, d) ((void *)__a_cas_l((volatile long *)(p), (long)(e), (long)(d)))
#define __a_load(p) (*(volatile int *)(p))
#define __a_load_l(p) (*(volatile long *)(p))

#endif
