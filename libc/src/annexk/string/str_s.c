/* str_s.c -- C23 Annex K bounds-checking string and memory functions of
 * <string.h> (K.3.7.1, K.3.7.4).  Owner: task PH3-ANNEXK-STR (K1).
 *
 * Every function checks the runtime constraints of its K.3 clause, reports a
 * violation exactly once through __c23_constraint_violation() (declared in
 * libc/src/internal/annexk.h), performs the output the standard mandates for
 * that violation (usually zeroing s1[0] when s1/s1max are valid), and returns
 * a nonzero errno_t.  Null-pointer violations return EINVAL; size violations
 * (RSIZE_MAX exceeded, buffer too small) return ERANGE.
 */
#include "../../internal/annexk.h"
#include <string.h>
#include <stdint.h>

/* ---------------- K.3.7.1.1 memcpy_s ---------------- */

errno_t memcpy_s(void *restrict s1, rsize_t s1max, const void *restrict s2, rsize_t n)
{
	if (s1 == NULL) {
		__c23_constraint_violation("memcpy_s: null pointer", NULL, EINVAL);
		return EINVAL;
	}
	if (s2 == NULL) {
		if (n == 0)
			return 0;       /* K.3.7.1.1: copying nothing from a null s2 is not a violation */
		__c23_constraint_violation("memcpy_s: null pointer", s1, EINVAL);
		if (s1max <= RSIZE_MAX && s1max > 0)
			memset(s1, 0, s1max);
		return EINVAL;
	}
	if (s1max > RSIZE_MAX || n > RSIZE_MAX || n > s1max) {
		if (s1max <= RSIZE_MAX && s1max > 0)
			memset(s1, 0, s1max);
		__c23_constraint_violation("memcpy_s: size error", s1, ERANGE);
		return ERANGE;
	}
	/* K.3.7.1.1: copying between overlapping objects is a runtime-constraint
	   violation (use memmove_s for that). */
	if (n > 0 &&
	    (unsigned char *)s1 < (const unsigned char *)s2 + n &&
	    (const unsigned char *)s2 < (unsigned char *)s1 + n) {
		memset(s1, 0, s1max);
		__c23_constraint_violation("memcpy_s: overlapping objects", s1, EINVAL);
		return EINVAL;
	}
	memcpy(s1, s2, n);
	return 0;
}

/* ---------------- K.3.7.1.2 memmove_s ---------------- */

errno_t memmove_s(void *s1, rsize_t s1max, const void *s2, rsize_t n)
{
	if (s1 == NULL || s2 == NULL) {
		if (s1 != NULL && s1max <= RSIZE_MAX && s1max > 0)
			memset(s1, 0, s1max);
		__c23_constraint_violation("memmove_s: null pointer", s1, EINVAL);
		return EINVAL;
	}
	if (s1max > RSIZE_MAX || n > RSIZE_MAX || n > s1max) {
		if (s1max <= RSIZE_MAX && s1max > 0)
			memset(s1, 0, s1max);
		__c23_constraint_violation("memmove_s: size error", s1, ERANGE);
		return ERANGE;
	}
	memmove(s1, s2, n);
	return 0;
}

/* ---------------- K.3.7.1.3 strcpy_s ---------------- */

errno_t strcpy_s(char *restrict s1, rsize_t s1max, const char *restrict s2)
{
	size_t len, i;

	if (s1 == NULL || s2 == NULL) {
		if (s1 != NULL && s1max <= RSIZE_MAX && s1max > 0)
			s1[0] = '\0';
		__c23_constraint_violation("strcpy_s: null pointer", s1, EINVAL);
		return EINVAL;
	}
	if (s1max > RSIZE_MAX) {
		__c23_constraint_violation("strcpy_s: size error", s1, ERANGE);
		return ERANGE;
	}
	len = strnlen_s(s2, s1max);
	if (len >= s1max) {
		if (s1max > 0)
			s1[0] = '\0';
		__c23_constraint_violation("strcpy_s: does not fit", s1, ERANGE);
		return ERANGE;
	}
	/* Copying between overlapping objects is a runtime-constraint violation. */
	if (s1 != s2 && (s1 < s2 ? (size_t)(s2 - s1) <= len : (size_t)(s1 - s2) <= len)) {
		s1[0] = '\0';
		__c23_constraint_violation("strcpy_s: overlapping objects", s1, EINVAL);
		return EINVAL;
	}
	if (s1 != s2) {
		for (i = 0; i <= len; i++)
			s1[i] = s2[i];
	}
	return 0;
}

/* ---------------- K.3.7.1.4 strncpy_s ---------------- */

errno_t strncpy_s(char *restrict s1, rsize_t s1max, const char *restrict s2, rsize_t n)
{
	size_t len, i;

	if (s1 == NULL || s2 == NULL) {
		if (s1 != NULL && s1max <= RSIZE_MAX && s1max > 0)
			s1[0] = '\0';
		__c23_constraint_violation("strncpy_s: null pointer", s1, EINVAL);
		return EINVAL;
	}
	if (s1max > RSIZE_MAX || n > RSIZE_MAX) {
		if (s1max > 0)
			s1[0] = '\0';
		__c23_constraint_violation("strncpy_s: size > RSIZE_MAX", s1, ERANGE);
		return ERANGE;
	}
	/* len = the number of characters that will be copied: min(strlen(s2), n). */
	len = strnlen_s(s2, n);
	if (len >= s1max) {
		/* Either s2 fits in n but not in s1max, or n >= s1max and s2 is
		   longer than s1max: truncation is not allowed. */
		if (s1max > 0)
			s1[0] = '\0';
		__c23_constraint_violation("strncpy_s: does not fit", s1, ERANGE);
		return ERANGE;
	}
	/* Copying between overlapping objects is a runtime-constraint violation. */
	if (s1 != s2 && (s1 < s2 ? (size_t)(s2 - s1) <= len : (size_t)(s1 - s2) <= len)) {
		if (s1max > 0)
			s1[0] = '\0';
		__c23_constraint_violation("strncpy_s: overlapping objects", s1, EINVAL);
		return EINVAL;
	}
	for (i = 0; i < len; i++)
		s1[i] = s2[i];
	s1[len] = '\0';
	return 0;
}

/* ---------------- K.3.7.1.5 strcat_s ---------------- */

errno_t strcat_s(char *restrict s1, rsize_t s1max, const char *restrict s2)
{
	size_t len1, len2;

	if (s1 == NULL || s2 == NULL) {
		if (s1 != NULL && s1max <= RSIZE_MAX && s1max > 0)
			s1[0] = '\0';
		__c23_constraint_violation("strcat_s: null pointer", s1, EINVAL);
		return EINVAL;
	}
	if (s1max > RSIZE_MAX) {
		__c23_constraint_violation("strcat_s: size error", s1, ERANGE);
		return ERANGE;
	}
	len1 = strnlen_s(s1, s1max);
	len2 = strlen(s2);
	if (len1 >= s1max || len2 >= s1max - len1) {
		if (s1max > 0)
			s1[0] = '\0';
		__c23_constraint_violation("strcat_s: result does not fit", s1, ERANGE);
		return ERANGE;
	}
	if (s1 < s2 && s2 < s1 + s1max) {
		if (s1max > 0)
			s1[0] = '\0';
		__c23_constraint_violation("strcat_s: overlapping objects", s1, EINVAL);
		return EINVAL;
	}
	memcpy(s1 + len1, s2, len2 + 1);
	return 0;
}

/* ---------------- K.3.7.1.6 strncat_s ---------------- */

errno_t strncat_s(char *restrict s1, rsize_t s1max, const char *restrict s2, rsize_t n)
{
	size_t len1, len2;

	if (s1 == NULL || s2 == NULL) {
		if (s1 != NULL && s1max <= RSIZE_MAX && s1max > 0)
			s1[0] = '\0';
		__c23_constraint_violation("strncat_s: null pointer", s1, EINVAL);
		return EINVAL;
	}
	if (s1max > RSIZE_MAX || n > RSIZE_MAX) {
		if (s1max <= RSIZE_MAX && s1max > 0)
			s1[0] = '\0';
		__c23_constraint_violation("strncat_s: size > RSIZE_MAX", s1, ERANGE);
		return ERANGE;
	}
	len1 = strnlen_s(s1, s1max);
	len2 = strnlen_s(s2, n);
	if (len1 >= s1max || len2 >= s1max - len1) {
		if (s1max > 0)
			s1[0] = '\0';
		__c23_constraint_violation("strncat_s: result does not fit", s1, ERANGE);
		return ERANGE;
	}
	if (s1 < s2 && s2 < s1 + s1max) {
		if (s1max > 0)
			s1[0] = '\0';
		__c23_constraint_violation("strncat_s: overlapping objects", s1, EINVAL);
		return EINVAL;
	}
	memcpy(s1 + len1, s2, len2);
	s1[len1 + len2] = '\0';
	return 0;
}

/* ---------------- K.3.7.1.7 strtok_s ---------------- */

char *strtok_s(char *restrict s1, rsize_t *restrict s1max, const char *restrict s2,
               char **restrict ptr)
{
	char *base, *p, *tok;
	rsize_t rem, i;

	if (s1max == NULL || ptr == NULL || s2 == NULL) {
		__c23_constraint_violation("strtok_s: null pointer", s1, EINVAL);
		return NULL;
	}
	if (s1 == NULL && *ptr == NULL) {
		__c23_constraint_violation("strtok_s: null *ptr", NULL, EINVAL);
		return NULL;
	}
	rem = *s1max;
	if (rem > RSIZE_MAX) {
		__c23_constraint_violation("strtok_s: *s1max > RSIZE_MAX", s1, ERANGE);
		return NULL;
	}
	base = s1 ? s1 : *ptr;
	tok = NULL;
	if (base == NULL) {
		*s1max = 0;
		return NULL;
	}
	if (rem == 0) {
		/* A first call with a zero capacity cannot even hold the null
		   terminator of an empty string; a continuation call is already
		   past the end of the buffer and simply has no token. */
		if (s1 != NULL) {
			__c23_constraint_violation("strtok_s: unterminated string", s1, ERANGE);
			return NULL;
		}
		*s1max = 0;
		return NULL;
	}
	/* The string to scan must be null-terminated within *s1max elements. */
	for (i = 0; i < rem; i++)
		if (base[i] == '\0')
			break;
	if (i == rem) {
		__c23_constraint_violation("strtok_s: unterminated string", s1, ERANGE);
		return NULL;
	}
	/* Skip leading delimiters. */
	p = base;
	while (*p != '\0' && strchr(s2, *p) != NULL)
		p++;
	if (*p == '\0') {
		/* No token: park the context on the final null terminator. */
		*ptr = p;
		*s1max = (rsize_t)(rem - (rsize_t)(p - base));
		return NULL;
	}
	tok = p;
	while (*p != '\0' && strchr(s2, *p) == NULL)
		p++;
	if (*p != '\0') {
		*p = '\0';              /* terminate the token */
		p++;
		*ptr = p;                /* the next call continues here */
	} else {
		*ptr = p;                /* points at the final null terminator */
	}
	/* Invariant: *s1max counts the elements remaining from *ptr through the
	   end of the original buffer, including its final null terminator. */
	*s1max = (rsize_t)(rem - (rsize_t)(*ptr - base));
	return tok;
}

/* ---------------- K.3.7.4.6 strnlen_s ---------------- */

size_t strnlen_s(const char *s, size_t smax)
{
	size_t n;

	if (s == NULL)
		return 0;
	for (n = 0; n < smax; n++)
		if (s[n] == '\0')
			return n;
	return smax;
}

/* ---------------- K.3.7.4.1 memset_s ---------------- */

errno_t memset_s(void *s, rsize_t smax, int c, rsize_t n)
{
	volatile unsigned char *p;
	rsize_t i;
	errno_t rc = 0;

	if (s == NULL) {
		__c23_constraint_violation("memset_s: null pointer", NULL, EINVAL);
		return EINVAL;
	}
	if (smax > RSIZE_MAX || n > RSIZE_MAX) {
		rc = ERANGE;
		__c23_constraint_violation("memset_s: size > RSIZE_MAX", s, ERANGE);
	} else if (n > smax) {
		rc = ERANGE;
		__c23_constraint_violation("memset_s: n > smax", s, ERANGE);
	}
	/* Even on a violation the standard mandates storing min(n, smax) bytes,
	   and the stores must not be optimizable away (semantics of
	   memset_explicit): go through a volatile pointer. */
	p = s;
	for (i = 0; i < smax && i < n; i++)
		p[i] = (unsigned char)c;
	return rc;
}

/* ---------------- K.3.7.4.4 strerror_s / K.3.7.4.5 strerrorlen_s ---------------- */

size_t strerrorlen_s(errno_t errnum)
{
	return strlen(strerror(errnum));
}

errno_t strerror_s(char *s, rsize_t smax, errno_t errnum)
{
	const char *m;
	size_t len;

	if (s == NULL) {
		__c23_constraint_violation("strerror_s: null pointer", NULL, EINVAL);
		return EINVAL;
	}
	if (smax > RSIZE_MAX) {
		__c23_constraint_violation("strerror_s: size > RSIZE_MAX", s, ERANGE);
		return ERANGE;
	}
	if (smax == 0) {
		__c23_constraint_violation("strerror_s: zero size", s, EINVAL);
		return EINVAL;
	}
	m = strerror(errnum);
	len = strlen(m);
	if (len < smax) {
		memcpy(s, m, len + 1);
		return 0;
	}
	/* Truncate: the stored string ends with "..." (the truncation rule of
	   strerror_s, K.3.7.4.4). */
	memcpy(s, m, smax - 1);
	if (smax >= 4) {
		s[smax - 2] = '.';
		s[smax - 3] = '.';
		s[smax - 4] = '.';
	}
	s[smax - 1] = '\0';
	return ERANGE;
}