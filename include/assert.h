/* assert.h — C23 (ISO/IEC 9899:2024) §7.2. lean-c23 Wave-1 specification.
 *
 * The assert macro expands to a call to __assert_fail (glibc-compatible
 * spelling) when the controlling expression compares equal to zero. The
 * message goes to stderr and the process terminates with the abort
 * termination status (128 + SIGABRT = 134).
 *
 * This header may be included any number of times with NDEBUG toggled
 * between inclusions: the assert macro is redefined on every inclusion and
 * the guard only protects the __assert_fail declaration.
 */
#ifndef _C23_ASSERT_H
#define _C23_ASSERT_H

#ifdef __cplusplus
extern "C" {
#endif

/* Prints "file:line: function: assertion `expr' failed" to stderr and calls
 * abort(). Never returns. */
_Noreturn void __assert_fail(const char *expr, const char *file, unsigned int line,
                             const char *func);

#ifdef __cplusplus
}
#endif

#endif /* !_C23_ASSERT_H */

/* C23: static_assert is a keyword; the header no longer defines it. */
/* Phase 2: before C23, static_assert is a macro of <assert.h> (C11 §7.2p3). */
#if !defined(__cplusplus) && defined(__STDC_VERSION__) && __STDC_VERSION__ < 202311L && !defined(static_assert)
#define static_assert _Static_assert
#endif

#undef assert

#ifdef NDEBUG
#  define assert(e) ((void)0)
#else
#  define assert(e) ((e) ? (void)0 : __assert_fail(#e, __FILE__, __LINE__, __func__))
#endif
