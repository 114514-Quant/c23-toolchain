/* <stdatomic.h> — C23 (ISO/IEC 9898:2024 §7.17) atomics for lean-c23.
   Phase 2 (ELEC-500 / task PH2-ATOMIC).

   The compiler implements `_Atomic`-qualified objects natively (atomic loads,
   stores, read-modify-write and compare-exchange on x86-64) and the GCC/Clang
   `__atomic_*` builtins, so this header is a thin mapping of the standard
   generic functions onto those builtins, as glibc's does.  All memory orders
   are implemented sequentially consistent by the back end; the order arguments
   select the `memory_order_*` constants below.

   `ATOMIC_VAR_INIT` was removed in C23 but is provided for compatibility
   with code written against C11/C17.  Not provided: the optional
   `atomic_fetch_max`/`atomic_fetch_min` (no x86-64 locked max/min), and
   `atomic_long_double` (x87 80-bit loads/stores are not lock-free). */
#ifndef _STDATOMIC_H
#define _STDATOMIC_H

/* This toolchain supports atomics; a hosted C23 environment must not see the
   freestanding "no atomics" marker after the header has been included. */
#undef __STDC_NO_ATOMICS__

#include <stddef.h>
#include <stdint.h>
#include <uchar.h>   /* char8_t, char16_t, char32_t (C23 typedefs) */

#ifdef __cplusplus
extern "C" {
#endif

/* §7.17.1 memory_order (values match the __ATOMIC_* builtin constants). */
typedef enum {
  memory_order_relaxed = 0,
  memory_order_consume = 1,
  memory_order_acquire = 2,
  memory_order_release = 3,
  memory_order_acq_rel = 4,
  memory_order_seq_cst = 5
} memory_order;

#define memory_order_relaxed memory_order_relaxed
#define memory_order_consume memory_order_consume
#define memory_order_acquire memory_order_acquire
#define memory_order_release memory_order_release
#define memory_order_acq_rel memory_order_acq_rel
#define memory_order_seq_cst memory_order_seq_cst

/* §7.17.2/7.17.3 lock-free properties: every aligned 1/2/4/8-byte access on
   x86-64 is lock-free (see __atomic_always_lock_free in the compiler). */
#define ATOMIC_BOOL_LOCK_FREE       2
#define ATOMIC_CHAR_LOCK_FREE       2
#define ATOMIC_CHAR8_T_LOCK_FREE    2
#define ATOMIC_CHAR16_T_LOCK_FREE   2
#define ATOMIC_CHAR32_T_LOCK_FREE   2
#define ATOMIC_WCHAR_T_LOCK_FREE    2
#define ATOMIC_SHORT_LOCK_FREE      2
#define ATOMIC_INT_LOCK_FREE        2
#define ATOMIC_LONG_LOCK_FREE       2
#define ATOMIC_LLONG_LOCK_FREE      2
#define ATOMIC_POINTER_LOCK_FREE    2

/* §7.17.5 atomic typedefs. */
typedef _Atomic _Bool              atomic_bool;
typedef _Atomic char               atomic_char;
typedef _Atomic signed char        atomic_schar;
typedef _Atomic unsigned char      atomic_uchar;
typedef _Atomic unsigned short     atomic_ushort;
typedef _Atomic short              atomic_short;
typedef _Atomic unsigned int       atomic_uint;
typedef _Atomic int                atomic_int;
typedef _Atomic unsigned long      atomic_ulong;
typedef _Atomic long               atomic_long;
typedef _Atomic unsigned long long atomic_ullong;
typedef _Atomic long long          atomic_llong;
typedef _Atomic char8_t            atomic_char8_t;
typedef _Atomic char16_t           atomic_char16_t;
typedef _Atomic char32_t           atomic_char32_t;
typedef _Atomic wchar_t            atomic_wchar_t;
typedef _Atomic int_least8_t       atomic_int_least8_t;
typedef _Atomic int_least16_t      atomic_int_least16_t;
typedef _Atomic int_least32_t      atomic_int_least32_t;
typedef _Atomic int_least64_t      atomic_int_least64_t;
typedef _Atomic int_fast8_t        atomic_int_fast8_t;
typedef _Atomic int_fast16_t       atomic_int_fast16_t;
typedef _Atomic int_fast32_t       atomic_int_fast32_t;
typedef _Atomic int_fast64_t       atomic_int_fast64_t;
typedef _Atomic intmax_t           atomic_intmax_t;
typedef _Atomic intptr_t           atomic_intptr_t;
typedef _Atomic uint_least8_t      atomic_uint_least8_t;
typedef _Atomic uint_least16_t     atomic_uint_least16_t;
typedef _Atomic uint_least32_t     atomic_uint_least32_t;
typedef _Atomic uint_least64_t     atomic_uint_least64_t;
typedef _Atomic uint_fast8_t       atomic_uint_fast8_t;
typedef _Atomic uint_fast16_t      atomic_uint_fast16_t;
typedef _Atomic uint_fast32_t      atomic_uint_fast32_t;
typedef _Atomic uint_fast64_t      atomic_uint_fast64_t;
typedef _Atomic uintmax_t          atomic_uintmax_t;
typedef _Atomic uintptr_t          atomic_uintptr_t;
typedef _Atomic size_t             atomic_size_t;
typedef _Atomic ptrdiff_t          atomic_ptrdiff_t;
typedef _Atomic float              atomic_float;
typedef _Atomic double             atomic_double;

/* §7.17.6 atomic_flag. */
typedef struct atomic_flag {
  _Atomic _Bool value;
} atomic_flag;

/* §7.17.7.1 atomic_init: initialise an atomic object with a non-atomic
   store (the object must not be concurrently accessed yet). */
#define atomic_init(obj, value) ((void)(*(obj) = (value)))

/* Removed in C23; kept for C11/C17 compatibility.  An initialiser for a
   static atomic object: `static atomic_int x = ATOMIC_VAR_INIT(1);`. */
#define ATOMIC_VAR_INIT(value) (value)

/* §7.17.7.2 atomic_load / atomic_store. */
#define atomic_load_explicit(p, o)   __atomic_load_n(p, o)
#define atomic_load(p)               __atomic_load_n(p, 5)
#define atomic_store_explicit(p, v, o) __atomic_store_n(p, v, o)
#define atomic_store(p, v)           __atomic_store_n(p, v, 5)

/* §7.17.7.3 atomic_exchange. */
#define atomic_exchange_explicit(p, v, o) __atomic_exchange_n(p, v, o)
#define atomic_exchange(p, v)        __atomic_exchange_n(p, v, 5)

/* §7.17.7.4 atomic_compare_exchange_strong/weak. */
#define atomic_compare_exchange_strong_explicit(p, e, d, o1, o2) \
  __atomic_compare_exchange_n(p, e, d, 0, o1, o2)
#define atomic_compare_exchange_strong(p, e, d) \
  __atomic_compare_exchange_n(p, e, d, 0, 5, 5)
#define atomic_compare_exchange_weak_explicit(p, e, d, o1, o2) \
  __atomic_compare_exchange_n(p, e, d, 1, o1, o2)
#define atomic_compare_exchange_weak(p, e, d) \
  __atomic_compare_exchange_n(p, e, d, 1, 5, 5)

/* §7.17.7.5 atomic_fetch_<op>. */
#define atomic_fetch_add_explicit(p, v, o)    __atomic_fetch_add(p, v, o)
#define atomic_fetch_add(p, v)                __atomic_fetch_add(p, v, 5)
#define atomic_fetch_sub_explicit(p, v, o)    __atomic_fetch_sub(p, v, o)
#define atomic_fetch_sub(p, v)                __atomic_fetch_sub(p, v, 5)
#define atomic_fetch_or_explicit(p, v, o)     __atomic_fetch_or(p, v, o)
#define atomic_fetch_or(p, v)                 __atomic_fetch_or(p, v, 5)
#define atomic_fetch_xor_explicit(p, v, o)    __atomic_fetch_xor(p, v, o)
#define atomic_fetch_xor(p, v)                __atomic_fetch_xor(p, v, 5)
#define atomic_fetch_and_explicit(p, v, o)    __atomic_fetch_and(p, v, o)
#define atomic_fetch_and(p, v)                __atomic_fetch_and(p, v, 5)

/* §7.17.7.6 fences. */
#define atomic_thread_fence(o) __atomic_thread_fence(o)
#define atomic_signal_fence(o) __atomic_signal_fence(o)

/* §7.17.8 atomic_is_lock_free. */
#define atomic_is_lock_free(p) __atomic_is_lock_free(sizeof(*(p)), p)

/* §7.17.9 kill_dependency. */
#define kill_dependency(y) (y)

/* §7.17.10 atomic_flag operations. */
#define ATOMIC_FLAG_INIT { 0 }
#define atomic_flag_test_and_set_explicit(f, o) __atomic_test_and_set(&(f)->value, o)
#define atomic_flag_test_and_set(f) atomic_flag_test_and_set_explicit(f, 5)
#define atomic_flag_clear_explicit(f, o) __atomic_clear(&(f)->value, o)
#define atomic_flag_clear(f) atomic_flag_clear_explicit(f, 5)

#ifdef __cplusplus
}
#endif

#endif /* _STDATOMIC_H */
