/* getline.c — POSIX delimited line input. lean-c23 phase 2 (ELEC-522).
 *
 * getline()/getdelim() read through a delimiter byte into a caller-owned
 * malloc'd buffer, growing it with realloc as needed.  The buffer is always
 * NUL terminated; the return value counts the delimiter.  -1 is returned
 * at end-of-file with nothing read (EOF indicator set) or on error.
 */

#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include "../../internal/stdio_impl.h"

ssize_t getdelim(char **restrict lineptr, size_t *restrict n, int delim,
		 FILE *stream)
{
	if (lineptr == NULL || n == NULL || stream == NULL) {
		errno = EINVAL;
		return -1;
	}

	/* Initial state: glibc accepts both a NULL buffer (with any *n) and
	 * a non-NULL buffer of zero capacity, allocating the first block. */
	if (*lineptr == NULL || *n == 0) {
		size_t ncap = 128;
		char *np = realloc(*lineptr, ncap);

		if (np == NULL) {
			*n = 0;
			errno = ENOMEM;
			return -1;
		}
		*lineptr = np;
		*n = ncap;
	}

	size_t len = 0;
	for (;;) {
		int c = fgetc(stream);
		if (c == EOF) {
			if (len == 0)
				return -1; /* nothing read: EOF or error */
			break;
		}
		if (len + 2 > *n) {
			size_t ncap = *n * 2;
			char *np = realloc(*lineptr, ncap);
			if (np == NULL) {
				errno = ENOMEM;
				return -1;
			}
			*lineptr = np;
			*n = ncap;
		}
		(*lineptr)[len++] = (char)c;
		if (c == delim)
			break;
	}
	(*lineptr)[len] = '\0';
	return (ssize_t)len;
}

ssize_t getline(char **restrict lineptr, size_t *restrict n, FILE *stream)
{
	return getdelim(lineptr, n, '\n', stream);
}
