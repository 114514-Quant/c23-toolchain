/* atomic.s — libc atomic primitives (phase 2, ELEC-500), contract libc/src/internal/atomic.h.
 * LOCKED (Leader-owned). The instructions are emitted as decimal .byte sequences (verified with GNU as)
 * so that the c23cc assembler needs no lock/xchg/xadd/cmpxchg/mfence support. */
	.text

	.globl	__a_cas
	.type	__a_cas, @function
	/* mov %esi,%eax; lock cmpxchg %edx,(%rdi); ret */
__a_cas:
	.byte	137, 240, 240, 15, 177, 23, 195

	.globl	__a_cas_l
	.type	__a_cas_l, @function
	/* mov %rsi,%rax; lock cmpxchg %rdx,(%rdi); ret */
__a_cas_l:
	.byte	72, 137, 240, 240, 72, 15, 177, 23, 195

	.globl	__a_swap
	.type	__a_swap, @function
	/* mov %esi,%eax; xchg %eax,(%rdi); ret */
__a_swap:
	.byte	137, 240, 135, 7, 195

	.globl	__a_swap_l
	.type	__a_swap_l, @function
	/* mov %rsi,%rax; xchg %rax,(%rdi); ret */
__a_swap_l:
	.byte	72, 137, 240, 72, 135, 7, 195

	.globl	__a_fetch_add
	.type	__a_fetch_add, @function
	/* mov %esi,%eax; lock xadd %eax,(%rdi); ret */
__a_fetch_add:
	.byte	137, 240, 240, 15, 193, 7, 195

	.globl	__a_fetch_add_l
	.type	__a_fetch_add_l, @function
	/* mov %rsi,%rax; lock xadd %rax,(%rdi); ret */
__a_fetch_add_l:
	.byte	72, 137, 240, 240, 72, 15, 193, 7, 195

	.globl	__a_store
	.type	__a_store, @function
	/* xchg %esi,(%rdi); ret */
__a_store:
	.byte	135, 55, 195

	.globl	__a_store_l
	.type	__a_store_l, @function
	/* xchg %rsi,(%rdi); ret */
__a_store_l:
	.byte	72, 135, 55, 195

	.globl	__a_barrier
	.type	__a_barrier, @function
	/* mfence; ret */
__a_barrier:
	.byte	15, 174, 240, 195

	.globl	__a_spin
	.type	__a_spin, @function
	/* pause; ret */
__a_spin:
	.byte	243, 144, 195
