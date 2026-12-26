/* <stdalign.h> — C23 §7.15 alignment.
   In C23, alignas/alignof are keywords and the header provides no content;
   the macros and the C17 __align*_is_defined macros are kept for
   compatibility.  Lean's bundled clang 15 has no alignas/alignof keywords
   even in -std=c2x, so fall back to _Alignas/_Alignof there
   (docs/DESIGN.md §3). */
#ifndef _C23_STDALIGN_H
#define _C23_STDALIGN_H

#ifndef __cplusplus
#if (defined(__c23cc__) || !defined(__clang__) || __clang_major__ >= 16) && \
    defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L
#define alignas alignas
#define alignof alignof
#else
#define alignas _Alignas
#define alignof _Alignof
#endif
#endif

#define __alignas_is_defined 1
#define __alignof_is_defined 1

#endif /* _C23_STDALIGN_H */
