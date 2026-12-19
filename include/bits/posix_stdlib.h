/* <bits/posix_stdlib.h> — POSIX extensions of <stdlib.h> (phase 2, ELEC-522).
 *
 * Declares the POSIX.1-2008/2024 stdlib interfaces that are not part of ISO
 * C: the environment-manipulation family (setenv, unsetenv, putenv),
 * temporary-file creation (mkstemp, mkdtemp), pathname resolution
 * (realpath), aligned allocation (posix_memalign), sized reallocation
 * (reallocarray) and the BSD random-number interface (srandom, random,
 * rand_r).
 *
 * The declarations are guarded by __C23_POSIX_VISIBLE (bits/features.h) so
 * strict ISO modes without a feature-test macro do not see them.
 */

#ifndef _C23_BITS_POSIX_STDLIB_H
#define _C23_BITS_POSIX_STDLIB_H

#include <bits/features.h>
#if __C23_POSIX_VISIBLE

#include <stdlib.h> /* size_t, NULL, malloc/realloc declarations */

#ifndef _C23_BITS_POSIX_STDLIB_DECLARED
#define _C23_BITS_POSIX_STDLIB_DECLARED

/* --- environment --------------------------------------------------------- */

/* setenv(): set variable name to value in the environment.  If name is
 * already present, it is replaced only when overwrite is nonzero.  Returns
 * 0 on success, -1 on failure (EINVAL for an empty name or one containing
 * '='; ENOMEM when out of memory).  The string is copied. */
int setenv(const char *name, const char *value, int overwrite);

/* unsetenv(): remove variable name from the environment.  Returns 0 on
 * success (including when name is not present), -1 with errno = EINVAL for
 * an invalid name. */
int unsetenv(const char *name);

/* putenv(): add or replace the environment entry "name=value".  The string
 * becomes part of the environment — the caller must not modify or free it
 * (POSIX semantics).  Returns 0 on success, -1 on failure. */
int putenv(char *string);

/* --- temporary files ------------------------------------------------------ */

/* mkstemp(): replace the trailing "XXXXXX" of template with a unique
 * suffix, create the file exclusively with mode 0600, and return its
 * (open) file descriptor, or -1 with errno set.  The template is modified
 * in place. */
int mkstemp(char *template);

/* mkdtemp(): replace the trailing "XXXXXX" of template with a unique
 * suffix, create the directory exclusively with mode 0700, and return
 * template on success (the directory name), or NULL with errno set.  The
 * template is modified in place. */
char *mkdtemp(char *template);

/* --- pathname resolution --------------------------------------------------- */

/* realpath(): resolve path (expanding '.', '..', and all symbolic links)
 * to an absolute canonical pathname.  If resolved is NULL the result is
 * placed in a malloc'd buffer the caller must free; otherwise it must be
 * at least PATH_MAX bytes.  Returns the resolved path, or NULL with errno
 * set (ENOENT, EACCES, ELOOP, ENAMETOOLONG, ...). */
char *realpath(const char *restrict path, char *restrict resolved);

/* --- aligned / sized allocation -------------------------------------------- */

/* posix_memalign(): allocate size bytes aligned to alignment (a power of
 * two that is a multiple of sizeof(void *)); the block is released with
 * free().  Returns 0 on success or an errno value (EINVAL, ENOMEM) — it
 * does not set errno. */
int posix_memalign(void **memptr, size_t alignment, size_t size);

/* reallocarray(): realloc(ptr, nmemb * size) with an overflow check;
 * returns NULL with errno = ENOMEM when the product would overflow. */
void *reallocarray(void *ptr, size_t nmemb, size_t size);

/* --- BSD random numbers ----------------------------------------------------- */

/* srandom()/random(): the BSD random interface.  This implementation uses
 * the glibc TYPE_3 additive-feedback generator (31-entry state, 310
 * discarded values after seeding), so sequences match glibc for a given
 * seed. */
void srandom(unsigned seed);
long random(void);

/* rand_r(): a reentrant pseudo-random generator (the classic LCG
 * x = x * 1103515245 + 12345, returning bits 16..30). */
int rand_r(unsigned *seedp);

#endif /* _C23_BITS_POSIX_STDLIB_DECLARED */
#endif /* __C23_POSIX_VISIBLE */
#endif /* _C23_BITS_POSIX_STDLIB_H */
