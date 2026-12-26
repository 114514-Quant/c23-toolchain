/* <stdckdint.h> — checked integer arithmetic. C23 §7.20.
   lean-c23 libc specification header (Wave 1; hash-locked after Gate 1). */
#ifndef _STDCKDINT_H
#define _STDCKDINT_H

#define __STDC_VERSION_STDCKDINT_H__ 202311L

/* C23 §7.20p1: <stdckdint.h> includes <stdint.h>. Guarded so the header also
   compiles in a partial Wave-1 checkout where <stdint.h> is not present yet;
   the ckd_* macros themselves need no types. */
#if __has_include(<stdint.h>)
# include <stdint.h>
#endif

/* §7.20.1: each macro stores the mathematical result of a op b in *result,
   converted to the type of *result. Returns false if the value assigned
   represents the mathematical result exactly; returns true otherwise, in
   which case *result holds the mathematical result wrapped around to the
   width of *result. type2/type3/*result shall be integer types other than
   plain char, bool, bit-precise or enumerated types.

   __builtin_add/sub/mul_overflow (docs/DESIGN.md §3) have exactly these
   semantics for any integer types, so the macros map one-to-one. Each
   argument is evaluated exactly once. */
#define ckd_add(result, a, b) ((_Bool)__builtin_add_overflow(a, b, (result)))
#define ckd_sub(result, a, b) ((_Bool)__builtin_sub_overflow(a, b, (result)))
#define ckd_mul(result, a, b) ((_Bool)__builtin_mul_overflow(a, b, (result)))

#endif /* _STDCKDINT_H */
