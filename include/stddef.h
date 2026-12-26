/* <stddef.h> — C23 §7.21 common definitions (freestanding).
   Target: x86_64 Linux, LP64 (docs/DESIGN.md §2). */
#ifndef _C23_STDDEF_H
#define _C23_STDDEF_H

#define __STDC_VERSION_STDDEF_H__ 202311L

/* ptrdiff_t: signed result of pointer subtraction (long, 8 bytes). */
typedef long ptrdiff_t;

/* size_t: unsigned result of sizeof (unsigned long, 8 bytes). */
typedef unsigned long size_t;

/* wchar_t: UTF-32 code unit (int, 4 bytes). */
typedef int wchar_t;

/* max_align_t: greatest fundamental alignment — 16 on x86_64 System V
   (long double has alignment 16). */
typedef struct {
  long long __c23_ll;
  long double __c23_ld;
} max_align_t;

/* nullptr_t: the type of the C23 nullptr constant.  Needs C23 `typeof` and
   `nullptr`, which Lean's bundled clang 15 lacks (docs/DESIGN.md §3). */
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202000L && \
    (defined(__c23cc__) || !defined(__clang__) || __clang_major__ >= 16)
/* C23 only: before C23 `nullptr` is an ordinary identifier (-std=c11/c17). */
typedef typeof(nullptr) nullptr_t;
#endif

/* NULL: implementation-defined null pointer constant. */
#define NULL ((void *)0)

/* unreachable(): undefined behavior if reached (C23 §7.21.1).  C23 only: in C11/C17
   `unreachable` is an ordinary identifier the program may use. */
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202000L
#define unreachable() __builtin_unreachable()
#endif

/* offsetof(type, member-designator): size_t integer constant expression. */
#define offsetof(t, m) __builtin_offsetof(t, m)

#if defined(__STDC_WANT_LIB_EXT1__) && __STDC_WANT_LIB_EXT1__ == 1   /* C23 Annex K */
#include <bits/annexk_rsize_t.h>
#endif

#endif /* _C23_STDDEF_H */
