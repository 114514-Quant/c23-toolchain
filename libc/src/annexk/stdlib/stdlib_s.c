/* stdlib_s.c -- C23 Annex K bounds-checking functions of <stdlib.h>:
 * getenv_s (K.3.6.2), bsearch_s (K.3.6.3) and qsort_s (K.3.6.4).
 * Owner: task PH3-ANNEXK-STR (K1).
 *
 * The same violation conventions as the rest of libc/src/annexk/: report
 * through __c23_constraint_violation() exactly once, then return a nonzero
 * errno_t (EINVAL for null pointers, ERANGE for sizes beyond RSIZE_MAX).
 */
#include "../../internal/annexk.h"
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

extern char **environ;

/* K.3.6.2.1 getenv_s */
errno_t getenv_s(size_t *restrict len, char *restrict value, rsize_t maxsize,
                 const char *restrict name)
{
	const char *v;
	size_t vlen;

	if (name == NULL) {
		if (len != NULL)
			*len = 0;
		if (value != NULL && maxsize > 0)
			value[0] = '\0';
		__c23_constraint_violation("getenv_s: null name", NULL, EINVAL);
		return EINVAL;
	}
	if (len == NULL) {
		__c23_constraint_violation("getenv_s: null len", NULL, EINVAL);
		return EINVAL;
	}
	if (maxsize > RSIZE_MAX) {
		if (value != NULL && maxsize > 0)
			value[0] = '\0';
		__c23_constraint_violation("getenv_s: size error", value, ERANGE);
		return ERANGE;
	}
	v = getenv(name);
	if (v == NULL) {
		/* Not found: *len = 0, value[0] = '\0', return 0. */
		*len = 0;
		if (value != NULL && maxsize > 0)
			value[0] = '\0';
		return 0;
	}
	vlen = strlen(v) + 1;           /* including the null terminator */
	*len = vlen;
	if (value == NULL)
		return 0;               /* length query only */
	if (maxsize < vlen) {
		if (maxsize > 0)
			value[0] = '\0';
		__c23_constraint_violation("getenv_s: value does not fit", value, ERANGE);
		return ERANGE;
	}
	memcpy(value, v, vlen);
	return 0;
}

/* K.3.6.3.1 bsearch_s */
void *bsearch_s(const void *key, const void *base, rsize_t nmemb, rsize_t size,
                int (*compar)(const void *, const void *, void *), void *context)
{
	size_t lo, hi;

	if (key == NULL || base == NULL || compar == NULL) {
		__c23_constraint_violation("bsearch_s: null pointer", NULL, EINVAL);
		return NULL;
	}
	if (nmemb > RSIZE_MAX || size > RSIZE_MAX) {
		__c23_constraint_violation("bsearch_s: count or size > RSIZE_MAX", NULL, ERANGE);
		return NULL;
	}
	if (nmemb == 0 || size == 0)
		return NULL;
	lo = 0;
	hi = nmemb;
	while (lo < hi) {
		size_t mid = lo + (hi - lo) / 2;
		const char *p = (const char *)base + mid * size;
		int c = compar(key, p, context);

		if (c == 0)
			return (void *)p;
		/* compar(key, elem) < 0: the key sorts before elem (ascending order). */
		if (c > 0)
			lo = mid + 1;
		else
			hi = mid;
	}
	return NULL;
}

/* Insertion sort with the context-passing comparison (qsort_s may use any
   sorting algorithm; elements are swapped byte-wise so any element size
   works). */
static void sort_s(char *base, size_t nmemb, size_t size,
                   int (*compar)(const void *, const void *, void *), void *context)
{
	size_t i, j, k;

	for (i = 1; i < nmemb; i++)
		for (j = i; j > 0; j--) {
			char *a = base + (j - 1) * size;
			char *b = base + j * size;

			if (compar(a, b, context) <= 0)
				break;
			for (k = 0; k < size; k++) {
				unsigned char t = (unsigned char)a[k];
				a[k] = b[k];
				b[k] = t;
			}
		}
}

/* K.3.6.4.1 qsort_s */
errno_t qsort_s(void *base, rsize_t nmemb, rsize_t size,
                int (*compar)(const void *, const void *, void *), void *context)
{
	if (compar == NULL) {
		__c23_constraint_violation("qsort_s: null compar", base, EINVAL);
		return EINVAL;
	}
	if (nmemb > RSIZE_MAX || size > RSIZE_MAX) {
		__c23_constraint_violation("qsort_s: count or size > RSIZE_MAX", NULL, ERANGE);
		return ERANGE;
	}
	if (base == NULL) {
		/* A null base is a violation unless there is nothing to sort. */
		if (nmemb != 0 && size != 0) {
			__c23_constraint_violation("qsort_s: null base", NULL, EINVAL);
			return EINVAL;
		}
		return 0;
	}
	if (nmemb > 1 && size > 0)
		sort_s(base, nmemb, size, compar, context);
	return 0;
}
