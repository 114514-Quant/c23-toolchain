/* strings_bsd.c — BSD/POSIX <strings.h> interface: strcasecmp, strncasecmp,
 * bzero, bcmp, bcopy, index, rindex, ffs.  lean-c23 phase 2 (ELEC-522).
 */

#define _DEFAULT_SOURCE
#include <strings.h>
#include <string.h>
#include <ctype.h>

int strcasecmp(const char *s1, const char *s2)
{
	const unsigned char *p = (const unsigned char *)s1;
	const unsigned char *q = (const unsigned char *)s2;

	while (*p != '\0' && tolower(*p) == tolower(*q)) {
		p++;
		q++;
	}
	return (int)tolower(*p) - (int)tolower(*q);
}

int strncasecmp(const char *s1, const char *s2, size_t n)
{
	const unsigned char *p = (const unsigned char *)s1;
	const unsigned char *q = (const unsigned char *)s2;

	while (n > 0 && *p != '\0' && tolower(*p) == tolower(*q)) {
		p++;
		q++;
		n--;
	}
	if (n == 0)
		return 0;
	return (int)tolower(*p) - (int)tolower(*q);
}

void bzero(void *s, size_t n)
{
	memset(s, 0, n);
}

int bcmp(const void *s1, const void *s2, size_t n)
{
	return memcmp(s1, s2, n);
}

void bcopy(const void *src, void *dst, size_t n)
{
	memmove(dst, src, n);
}

char *index(const char *s, int c)
{
	return strchr(s, c);
}

char *rindex(const char *s, int c)
{
	return strrchr(s, c);
}

int ffs(int x)
{
	unsigned u = (unsigned)x;
	if (u == 0)
		return 0;
	for (int i = 1; i <= (int)(sizeof(int) * 8); i++)
		if (u & (1u << (i - 1)))
			return i;
	return 0;
}
