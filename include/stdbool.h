/* <stdbool.h> — C23 §7.19 boolean type and values.
   In C23, bool/true/false are keywords; the macros are kept so that code
   written for C17 keeps working. */
#ifndef _C23_STDBOOL_H
#define _C23_STDBOOL_H

#ifndef __cplusplus
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202000L
#define bool bool
#define true true
#define false false
#else
#define bool _Bool
#define true ((_Bool)+1)
#define false ((_Bool)+0)
#endif
#endif

#define __bool_true_false_are_defined 1

#endif /* _C23_STDBOOL_H */
