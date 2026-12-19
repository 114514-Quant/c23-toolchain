/* <bits/posix_string.h> — POSIX extensions of <string.h> (phase 2, ELEC-522).
 *
 * Declares the POSIX.1-2008/2024 string interfaces that are not part of ISO
 * C: strnlen, the XSI strerror_r, strsignal, stpcpy, stpncpy, strtok_r,
 * strsep, memmem and strcasestr.
 *
 * The declarations are guarded by __C23_POSIX_VISIBLE (bits/features.h) so
 * strict ISO modes without a feature-test macro do not see them.
 */

#ifndef _C23_POSIX_STRING_H
#define _C23_POSIX_STRING_H

#include <string.h> /* size_t, NULL, strlen/memcmp declarations */

#ifndef _C23_BITS_POSIX_STRING_DECLARED
#define _C23_BITS_POSIX_STRING_DECLARED

/* strnlen(): strlen(s) but never scanning past maxlen bytes. */
size_t strnlen(const char *s, size_t maxlen);

/* strerror_r(): XSI variant — stores the message for errnum in buf (at
 * most buflen bytes, always NUL terminated when it fits) and returns 0 on
 * success, or an errno value (ERANGE when buflen is too small).  Note the
 * GNU variant returns char *; this is the POSIX/XSI int-returning one. */
int strerror_r(int errnum, char *buf, size_t buflen);

/* strsignal(): name of the signal sig, e.g. "Segmentation fault"; unknown
 * signals give "Unknown signal <n>".  The string is valid until the next
 * call. */
char *strsignal(int sig);

/* stpcpy(): like strcpy, but returns a pointer to the terminating NUL of
 * the destination. */
char *stpcpy(char *restrict dst, const char *restrict src);

/* stpncpy(): copy at most n bytes of src into dst; if src is shorter than
 * n, the remainder of dst is padded with NULs.  Returns a pointer to the
 * terminating NUL of the copied string, or dst + n when src was truncated. */
char *stpncpy(char *restrict dst, const char *restrict src, size_t n);

/* strtok_r(): reentrant strtok() — the caller supplies the save pointer. */
char *strtok_r(char *restrict str, const char *restrict delim,
               char **restrict saveptr);

/* strsep(): extract the next token from *stringp delimited by delim,
 * writing NUL over the delimiter and advancing *stringp past it.  Returns
 * NULL when *stringp is NULL.  Unlike strtok() it yields empty tokens. */
char *strsep(char **stringp, const char *delim);

/* memmem(): locate the first occurrence of needle (needlelen bytes) in
 * haystack (haystacklen bytes).  An empty needle returns haystack. */
void *memmem(const void *haystack, size_t haystacklen, const void *needle,
             size_t needlelen);

/* strcasestr(): strstr() ignoring case (ASCII). */
char *strcasestr(const char *haystack, const char *needle);

#endif /* _C23_BITS_POSIX_STRING_DECLARED */
#endif /* _C23_POSIX_STRING_H */
