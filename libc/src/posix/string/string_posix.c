/* string_posix.c — POSIX string extensions: strnlen, stpcpy, stpncpy,
 * strtok_r, strsep, memmem, strcasestr.  lean-c23 phase 2 (ELEC-522).
 */

#define _DEFAULT_SOURCE
#include <string.h>
#include <strings.h>
#include <ctype.h>

size_t strnlen(const char *s, size_t maxlen)
{
	size_t n = 0;
	while (n < maxlen && s[n] != '\0')
		n++;
	return n;
}

char *stpcpy(char *restrict dst, const char *restrict src)
{
	while ((*dst = *src) != '\0') {
		dst++;
		src++;
	}
	return dst;
}

char *stpncpy(char *restrict dst, const char *restrict src, size_t n)
{
	size_t i = 0;
	for (; i < n && src[i] != '\0'; i++)
		dst[i] = src[i];
	size_t written = i; /* POSIX: point at the first NUL written */
	for (; i < n; i++)
		dst[i] = '\0';
	return dst + written;
}

char *strtok_r(char *restrict str, const char *restrict delim,
	       char **restrict saveptr)
{
	if (str == NULL)
		str = *saveptr;
	if (str == NULL) {
		*saveptr = NULL;
		return NULL;
	}

	str += strspn(str, delim);
	if (*str == '\0') {
		*saveptr = str;
		return NULL;
	}

	char *tok = str;
	char *end = strpbrk(str, delim);
	if (end != NULL) {
		*end = '\0';
		*saveptr = end + 1;
	} else {
		*saveptr = str + strlen(str);
	}
	return tok;
}

char *strsep(char **stringp, const char *delim)
{
	char *s = *stringp;
	if (s == NULL)
		return NULL;

	char *end = strpbrk(s, delim);
	if (end != NULL) {
		*end = '\0';
		*stringp = end + 1;
	} else {
		/* no delimiter left: return the remainder once, then stop
		 * (BSD semantics — an empty tail is not repeated) */
		*stringp = NULL;
	}
	return s;
}

void *memmem(const void *haystack, size_t haystacklen, const void *needle,
	     size_t needlelen)
{
	const unsigned char *h = haystack;
	const unsigned char *n = needle;

	if (needlelen == 0)
		return (void *)h;
	if (haystacklen < needlelen || h == NULL || n == NULL)
		return NULL;

	for (size_t i = 0; i + needlelen <= haystacklen; i++) {
		if (h[i] == n[0] && memcmp(h + i, n, needlelen) == 0)
			return (void *)(h + i);
	}
	return NULL;
}

char *strcasestr(const char *haystack, const char *needle)
{
	size_t nl = strlen(needle);

	if (nl == 0)
		return (char *)haystack;
	if (needle[1] == '\0') {
		for (; *haystack != '\0'; haystack++)
			if (tolower((unsigned char)*haystack) ==
			    tolower((unsigned char)needle[0]))
				return (char *)haystack;
		return NULL;
	}

	for (; *haystack != '\0'; haystack++)
		if (tolower((unsigned char)*haystack) ==
			tolower((unsigned char)needle[0]) &&
		    strncasecmp(haystack, needle, nl) == 0)
			return (char *)haystack;
	return NULL;
}
