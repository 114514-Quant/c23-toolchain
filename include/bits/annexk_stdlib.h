/* bits/annexk_stdlib.h -- C23 Annex K bounds-checking interfaces of <stdlib.h>
   (getenv_s, bsearch_s, qsort_s), declared when __STDC_WANT_LIB_EXT1__ == 1.
   Owner: task PH3-ANNEXK-STR (K1).  Functions: K.3.6.2-3.
   Implementation: libc/src/annexk/stdlib/. */
#ifndef __C23_ANNEXK_STDLIB_H
#define __C23_ANNEXK_STDLIB_H
#include <stddef.h>
#include <bits/annexk_errno_t.h>
#include <bits/annexk_rsize_t.h>

/* K.3.6.2.1 getenv_s: copy the value of the environment variable name into value
   (at most maxsize-1 characters plus the null terminator); *len receives the
   untruncated length of the value (including the null terminator), or 0 when the
   variable was not found.  Returns 0 when the variable was found and the value
   (or, with a null value, just the length) was reported, ERANGE when the value
   does not fit, EINVAL on a null name or a null len. */
errno_t getenv_s(size_t *restrict len, char *restrict value, rsize_t maxsize,
                 const char *restrict name);

/* K.3.6.3.1 bsearch_s: binary search of key in base (nmemb elements of size bytes,
   sorted by compar).  compar receives the context pointer as its third argument.
   Returns a pointer to the matching element, or a null pointer. */
void *bsearch_s(const void *key, const void *base, rsize_t nmemb, rsize_t size,
                int (*compar)(const void *k, const void *b, void *context), void *context);

/* K.3.6.4.1 qsort_s: sort base (nmemb elements of size bytes) with compar, which
   receives the context pointer as its third argument.  Returns a nonzero errno_t
   on a runtime-constraint violation (null base or compar, nmemb or size greater
   than RSIZE_MAX, or a nonzero element size with a null base). */
errno_t qsort_s(void *base, rsize_t nmemb, rsize_t size,
                int (*compar)(const void *a, const void *b, void *context), void *context);

#endif
