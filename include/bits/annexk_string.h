/* bits/annexk_string.h -- C23 Annex K bounds-checking interfaces of <string.h>, declared when
   __STDC_WANT_LIB_EXT1__ == 1.  Owner: task PH3-ANNEXK-STR (K1).
   Functions: K.3.7.1 (string and memory), K.3.7.4 (miscellaneous: memset_s, strerror_s,
   strerrorlen_s, strnlen_s).  Implementation: libc/src/annexk/string/. */
#ifndef __C23_ANNEXK_STRING_H
#define __C23_ANNEXK_STRING_H
#include <stddef.h>
#include <bits/annexk_errno_t.h>
#include <bits/annexk_rsize_t.h>

/* K.3.7.1.1 memcpy_s: copy n bytes from s2 to s1.  Runtime constraints (K.3.7.1.1.1):
   s1 or s2 null; s1max or n > RSIZE_MAX; n > s1max; overlapping objects.  On a violation
   with valid s1/s1max, s1[0] is zeroed.  Returns 0, or EINVAL/ERANGE. */
errno_t memcpy_s(void *restrict s1, rsize_t s1max, const void *restrict s2, rsize_t n);

/* K.3.7.1.2 memmove_s: like memcpy_s, but overlapping objects are allowed. */
errno_t memmove_s(void *s1, rsize_t s1max, const void *s2, rsize_t n);

/* K.3.7.1.3 strcpy_s: copy the string s2 (at most s1max-1 characters plus the null
   terminator) into s1.  On a violation with valid s1/s1max, s1[0] is set to '\0'. */
errno_t strcpy_s(char *restrict s1, rsize_t s1max, const char *restrict s2);

/* K.3.7.1.4 strncpy_s: copy at most n characters from s2 into s1, always
   null-terminating.  Truncation to n characters is allowed only when n < s1max; when
   s2 fits entirely, s1max must exceed its length.  Unlike strncpy, no zero padding. */
errno_t strncpy_s(char *restrict s1, rsize_t s1max, const char *restrict s2, rsize_t n);

/* K.3.7.1.5 strcat_s: append s2 to s1 (at most s1max-1 characters in total). */
errno_t strcat_s(char *restrict s1, rsize_t s1max, const char *restrict s2);

/* K.3.7.1.6 strncat_s: append at most n characters of s2 to s1, always
   null-terminating; truncation is a runtime-constraint violation. */
errno_t strncat_s(char *restrict s1, rsize_t s1max, const char *restrict s2, rsize_t n);

/* K.3.7.1.7 strtok_s: reentrant strtok with an explicit context (*ptr) and the
   remaining capacity *s1max (an in/out parameter: on return it holds the number of
   elements remaining in the buffer, including the final null terminator). */
char *strtok_s(char *restrict s1, rsize_t *restrict s1max, const char *restrict s2,
               char **restrict ptr);

/* K.3.7.4.4 strerror_s: copy the message of errnum into s (at most smax-1 characters
   plus the null terminator).  When the message does not fit, the stored string is
   truncated and ends with "...".  Returns 0 when the whole message was stored,
   ERANGE when it was truncated, EINVAL on a null s. */
errno_t strerror_s(char *s, rsize_t smax, errno_t errnum);

/* K.3.7.4.5 strerrorlen_s: the untruncated length (excluding the null terminator) of
   the message strerror_s would store for errnum. */
size_t strerrorlen_s(errno_t errnum);

/* K.3.7.4.6 strnlen_s: the length of s, or smax if no null terminator occurs within
   the first smax elements.  No runtime constraints: s may be null (returns 0). */
size_t strnlen_s(const char *s, size_t smax);

/* K.3.7.4.1 memset_s: like memset, but guaranteed not to be optimized away and with
   bounds checking.  On a violation with valid s/smax, the first min(n, smax) bytes are
   still stored before returning. */
errno_t memset_s(void *s, rsize_t smax, int c, rsize_t n);

#endif
