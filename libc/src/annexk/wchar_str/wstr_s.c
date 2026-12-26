/* wstr_s.c -- C23 Annex K bounds-checking string and memory functions of
 * <wchar.h> (K.3.9.2).  Owner: task PH3-ANNEXK-STR (K1).
 *
 * Wide counterparts of the functions in libc/src/annexk/string/str_s.c: the
 * same runtime constraints, the same violation reporting through
 * __c23_constraint_violation() (exactly once per violation), the same
 * mandated outputs (s1[0] set to the null wide character when s1/s1max are
 * valid) and the same errno_t conventions (EINVAL for null pointers, ERANGE
 * for size violations).
 */
#include "../../internal/annexk.h"
#include <stdint.h>
#include <wchar.h>

/* Length of the wide string s, or smax when no null terminator occurs within
   the first smax elements (the wide strnlen_s). */
static size_t wstrnlen(const wchar_t *s, size_t smax)
{
	size_t n;

	for (n = 0; n < smax; n++)
		if (s[n] == L'\0')
			return n;
	return smax;
}

size_t wcsnlen_s(const wchar_t *s, size_t smax)
{
	if (s == NULL)
		return 0;
	return wstrnlen(s, smax);
}

errno_t wcscpy_s(wchar_t *restrict s1, rsize_t s1max, const wchar_t *restrict s2)
{
	size_t len, i;

	if (s1 == NULL || s2 == NULL) {
		if (s1 != NULL && s1max <= RSIZE_MAX && s1max > 0)
			s1[0] = L'\0';
		__c23_constraint_violation("wcscpy_s: null pointer", s1, EINVAL);
		return EINVAL;
	}
	if (s1max > RSIZE_MAX) {
		__c23_constraint_violation("wcscpy_s: size error", s1, ERANGE);
		return ERANGE;
	}
	len = wstrnlen(s2, s1max);
	if (len >= s1max) {
		if (s1max > 0)
			s1[0] = L'\0';
		__c23_constraint_violation("wcscpy_s: does not fit", s1, ERANGE);
		return ERANGE;
	}
	/* Copying between overlapping objects is a runtime-constraint violation. */
	if (s1 != s2 && (s1 < s2 ? (size_t)(s2 - s1) <= len : (size_t)(s1 - s2) <= len)) {
		s1[0] = L'\0';
		__c23_constraint_violation("wcscpy_s: overlapping objects", s1, EINVAL);
		return EINVAL;
	}
	if (s1 != s2) {
		for (i = 0; i <= len; i++)
			s1[i] = s2[i];
	}
	return 0;
}

errno_t wcsncpy_s(wchar_t *restrict s1, rsize_t s1max, const wchar_t *restrict s2, rsize_t n)
{
	size_t len, i;

	if (s1 == NULL || s2 == NULL) {
		if (s1 != NULL && s1max <= RSIZE_MAX && s1max > 0)
			s1[0] = L'\0';
		__c23_constraint_violation("wcsncpy_s: null pointer", s1, EINVAL);
		return EINVAL;
	}
	if (s1max > RSIZE_MAX || n > RSIZE_MAX) {
		if (s1max <= RSIZE_MAX && s1max > 0)
			s1[0] = L'\0';
		__c23_constraint_violation("wcsncpy_s: size > RSIZE_MAX", s1, ERANGE);
		return ERANGE;
	}
	/* len = the number of wide characters that will be copied:
	   min(wcslen(s2), n). */
	len = wstrnlen(s2, n);
	if (len >= s1max) {
		if (s1max > 0)
			s1[0] = L'\0';
		__c23_constraint_violation("wcsncpy_s: does not fit", s1, ERANGE);
		return ERANGE;
	}
	/* Copying between overlapping objects is a runtime-constraint violation. */
	if (s1 != s2 && (s1 < s2 ? (size_t)(s2 - s1) <= len : (size_t)(s1 - s2) <= len)) {
		if (s1max > 0)
			s1[0] = L'\0';
		__c23_constraint_violation("wcsncpy_s: overlapping objects", s1, EINVAL);
		return EINVAL;
	}
	for (i = 0; i < len; i++)
		s1[i] = s2[i];
	s1[len] = L'\0';
	return 0;
}

errno_t wmemcpy_s(wchar_t *restrict s1, rsize_t s1max, const wchar_t *restrict s2, rsize_t n)
{
	size_t i;

	if (s1 == NULL || s2 == NULL) {
		if (s1 != NULL && s1max <= RSIZE_MAX && s1max > 0)
			s1[0] = L'\0';
		__c23_constraint_violation("wmemcpy_s: null pointer", s1, EINVAL);
		return EINVAL;
	}
	if (n > s1max || s1max > RSIZE_MAX || n > RSIZE_MAX) {
		if (s1max <= RSIZE_MAX && s1max > 0)
			s1[0] = L'\0';
		__c23_constraint_violation("wmemcpy_s: size error", s1, ERANGE);
		return ERANGE;
	}
	/* Copying between overlapping objects is a runtime-constraint violation
	   (use wmemmove_s for that). */
	if (n > 0 &&
	    (wchar_t *)s1 < (const wchar_t *)s2 + n && (const wchar_t *)s2 < (wchar_t *)s1 + n) {
		if (s1max <= RSIZE_MAX && s1max > 0)
			s1[0] = L'\0';
		__c23_constraint_violation("wmemcpy_s: overlapping objects", s1, EINVAL);
		return EINVAL;
	}
	for (i = 0; i < n; i++)
		s1[i] = s2[i];
	return 0;
}

errno_t wmemmove_s(wchar_t *s1, rsize_t s1max, const wchar_t *s2, rsize_t n)
{
	size_t i;

	if (s1 == NULL || s2 == NULL) {
		if (s1 != NULL && s1max <= RSIZE_MAX && s1max > 0)
			s1[0] = L'\0';
		__c23_constraint_violation("wmemmove_s: null pointer", s1, EINVAL);
		return EINVAL;
	}
	if (n > s1max || s1max > RSIZE_MAX || n > RSIZE_MAX) {
		if (s1max <= RSIZE_MAX && s1max > 0)
			s1[0] = L'\0';
		__c23_constraint_violation("wmemmove_s: size error", s1, ERANGE);
		return ERANGE;
	}
	if (s1 < s2) {
		for (i = 0; i < n; i++)
			s1[i] = s2[i];
	} else if (s1 > s2) {
		for (i = n; i > 0; i--)
			s1[i - 1] = s2[i - 1];
	}
	return 0;
}

errno_t wcscat_s(wchar_t *restrict s1, rsize_t s1max, const wchar_t *restrict s2)
{
	size_t len1, len2, i;

	if (s1 == NULL || s2 == NULL) {
		if (s1 != NULL && s1max <= RSIZE_MAX && s1max > 0)
			s1[0] = L'\0';
		__c23_constraint_violation("wcscat_s: null pointer", s1, EINVAL);
		return EINVAL;
	}
	if (s1max > RSIZE_MAX) {
		__c23_constraint_violation("wcscat_s: size error", s1, ERANGE);
		return ERANGE;
	}
	len1 = wstrnlen(s1, s1max);
	len2 = wcslen(s2);
	if (len1 >= s1max || len2 >= s1max - len1) {
		if (s1max > 0)
			s1[0] = L'\0';
		__c23_constraint_violation("wcscat_s: result does not fit", s1, ERANGE);
		return ERANGE;
	}
	if (s1 < s2 && s2 < s1 + s1max) {
		if (s1max > 0)
			s1[0] = L'\0';
		__c23_constraint_violation("wcscat_s: overlapping objects", s1, EINVAL);
		return EINVAL;
	}
	for (i = 0; i <= len2; i++)
		s1[len1 + i] = s2[i];
	return 0;
}

errno_t wcsncat_s(wchar_t *restrict s1, rsize_t s1max, const wchar_t *restrict s2, rsize_t n)
{
	size_t len1, len2, i;

	if (s1 == NULL || s2 == NULL) {
		if (s1 != NULL && s1max <= RSIZE_MAX && s1max > 0)
			s1[0] = L'\0';
		__c23_constraint_violation("wcsncat_s: null pointer", s1, EINVAL);
		return EINVAL;
	}
	if (s1max > RSIZE_MAX || n > RSIZE_MAX) {
		if (s1max <= RSIZE_MAX && s1max > 0)
			s1[0] = 0;
		__c23_constraint_violation("wcsncat_s: size > RSIZE_MAX", s1, ERANGE);
		return ERANGE;
	}
	len1 = wcsnlen_s(s1, s1max);
	len2 = wcsnlen_s(s2, n);
	if (len1 >= s1max || len2 >= s1max - len1) {
		if (s1max > 0)
			s1[0] = 0;
		__c23_constraint_violation("wcsncat_s: result does not fit", s1, ERANGE);
		return ERANGE;
	}
	/* Copying between overlapping objects is a runtime-constraint violation. */
	if (s1 < s2 && s2 < s1 + s1max) {
		if (s1max > 0)
			s1[0] = 0;
		__c23_constraint_violation("wcsncat_s: overlapping objects", s1, EINVAL);
		return EINVAL;
	}
	for (i = 0; i < len2; i++)
		s1[len1 + i] = s2[i];
	s1[len1 + len2] = 0;
	return 0;
}

wchar_t *wcstok_s(const wchar_t *restrict s1, rsize_t *restrict s1max,
                  const wchar_t *restrict s2, wchar_t **restrict ptr)
{
	const wchar_t *base, *p;
	wchar_t *tok;
	rsize_t rem, i;

	if (s1max == NULL || ptr == NULL || s2 == NULL) {
		__c23_constraint_violation("wcstok_s: null pointer", NULL, EINVAL);
		return NULL;
	}
	if (s1 == NULL && *ptr == NULL) {
		__c23_constraint_violation("wcstok_s: null *ptr", NULL, EINVAL);
		return NULL;
	}
	rem = *s1max;
	if (rem > RSIZE_MAX) {
		__c23_constraint_violation("wcstok_s: *s1max > RSIZE_MAX", NULL, ERANGE);
		return NULL;
	}
	base = s1 ? s1 : *ptr;
	tok = NULL;
	if (base == NULL) {
		*s1max = 0;
		return NULL;
	}
	if (s1 == NULL && rem == 0) {
		/* Continuation past the end of the buffer: no token. */
		return NULL;
	}
	/* The string to scan must be null-terminated within *s1max elements. */
	for (i = 0; i < rem; i++)
		if (base[i] == L'\0')
			break;
	if (i == rem) {
		__c23_constraint_violation("wcstok_s: unterminated string", NULL, ERANGE);
		return NULL;
	}
	p = base;
	while (*p != L'\0' && wcschr(s2, *p) != NULL)
		p++;
	if (*p == L'\0') {
		/* No token: park the context on the final null terminator. */
		*ptr = (wchar_t *)p;
		*s1max = (rsize_t)(rem - (rsize_t)(p - base));
		return NULL;
	}
	tok = (wchar_t *)p;
	while (*p != L'\0' && wcschr(s2, *p) == NULL)
		p++;
	if (*p != L'\0') {
		*(wchar_t *)p = L'\0';  /* terminate the token */
		p++;
		*ptr = (wchar_t *)p;    /* the next call continues here */
	} else {
		*ptr = (wchar_t *)p;    /* points at the final null terminator */
	}
	/* Invariant: *s1max counts the elements remaining from *ptr through the
	   end of the original buffer, including its final null terminator. */
	*s1max = (rsize_t)(rem - (rsize_t)(*ptr - base));
	return tok;
}