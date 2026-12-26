/* string.c — <string.h> implementation for lean-c23 (C23, x86_64).
 *
 * Task W2-LIBC-STRING.  Implements every function declared in
 * include/string.h (C23 §7.26 plus the memccpy/strdup/strndup extensions
 * the header specifies).  The only supported locale is "C", so strcoll is
 * strcmp and strxfrm is the identity transformation.
 *
 * Plain byte-at-a-time loops: obviously correct, no hidden builtin
 * recursion (the library builds with -fno-builtin), and compilable both by
 * the host clang and by c23cc.  strdup/strndup allocate through malloc()
 * (declared in <stdlib.h>); until the allocator task provides it, the
 * interim shim in alloc_shim.c covers host-mode builds.
 */

#include <string.h>
#include <stdlib.h>

/* ---------------- 7.26.1 String manipulation functions ---------------- */

void *memcpy(void *restrict s1, const void *restrict s2, size_t n)
{
    unsigned char *d = s1;
    const unsigned char *s = s2;

    while (n--)
        *d++ = *s++;
    return s1;
}

void *memccpy(void *restrict s1, const void *restrict s2, int c, size_t n)
{
    unsigned char *d = s1;
    const unsigned char *s = s2;
    unsigned char ch = (unsigned char)c;

    while (n--) {
        *d = *s;
        if (*d == ch)
            return d + 1;       /* just past the copied byte */
        d++;
        s++;
    }
    return NULL;
}

void *memmove(void *s1, const void *s2, size_t n)
{
    unsigned char *d = s1;
    const unsigned char *s = s2;

    if (d == s || n == 0)
        return s1;
    if (d < s) {
        while (n--)
            *d++ = *s++;
    } else {
        d += n;
        s += n;
        while (n--)
            *--d = *--s;
    }
    return s1;
}

char *strcpy(char *restrict s1, const char *restrict s2)
{
    char *d = s1;

    while ((*d++ = *s2++))
        ;
    return s1;
}

char *strncpy(char *restrict s1, const char *restrict s2, size_t n)
{
    size_t i = 0;

    while (i < n && s2[i]) {
        s1[i] = s2[i];
        i++;
    }
    while (i < n)               /* zero-pad the remainder */
        s1[i++] = 0;
    return s1;
}

char *strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = malloc(n);

    if (p == NULL)
        return NULL;
    memcpy(p, s, n);
    return p;
}

char *strndup(const char *s, size_t n)
{
    size_t len = 0;
    char *p;

    while (len < n && s[len])
        len++;
    p = malloc(len + 1);
    if (p == NULL)
        return NULL;
    memcpy(p, s, len);
    p[len] = 0;
    return p;
}

char *strcat(char *restrict s1, const char *restrict s2)
{
    char *d = s1;

    while (*d)
        d++;
    while ((*d++ = *s2++))
        ;
    return s1;
}

char *strncat(char *restrict s1, const char *restrict s2, size_t n)
{
    char *d = s1;

    while (*d)
        d++;
    while (n-- && *s2)
        *d++ = *s2++;
    *d = 0;
    return s1;
}

size_t strxfrm(char *restrict s1, const char *restrict s2, size_t n)
{
    size_t len = strlen(s2);

    if (n > 0) {
        size_t k = (len < n) ? len : n - 1;
        size_t i;

        for (i = 0; i < k; i++)
            s1[i] = s2[i];
        if (n > len)
            s1[len] = 0;        /* the terminator fits */
    }
    return len;
}

/* ---------------- 7.26.2 String comparison functions ---------------- */

int memcmp(const void *s1, const void *s2, size_t n)
{
    const unsigned char *a = s1;
    const unsigned char *b = s2;

    for (; n--; a++, b++) {
        if (*a != *b)
            return (int)*a - (int)*b;
    }
    return 0;
}

int strcmp(const char *s1, const char *s2)
{
    const unsigned char *a = (const unsigned char *)s1;
    const unsigned char *b = (const unsigned char *)s2;

    while (*a && *a == *b) {
        a++;
        b++;
    }
    return (int)*a - (int)*b;
}

int strncmp(const char *s1, const char *s2, size_t n)
{
    const unsigned char *a = (const unsigned char *)s1;
    const unsigned char *b = (const unsigned char *)s2;

    while (n > 0) {
        if (*a != *b)
            return (int)*a - (int)*b;
        if (*a == 0)
            return 0;
        a++;
        b++;
        n--;
    }
    return 0;
}

int strcoll(const char *s1, const char *s2)
{
    return strcmp(s1, s2);      /* "C" locale: byte order */
}

/* ---------------- 7.26.3 Search functions ---------------- */

void *memchr(const void *s, int c, size_t n)
{
    const unsigned char *p = s;
    unsigned char ch = (unsigned char)c;

    while (n--) {
        if (*p == ch)
            return (void *)p;
        p++;
    }
    return NULL;
}

char *strchr(const char *s, int c)
{
    unsigned char ch = (unsigned char)c;

    for (;; s++) {
        if ((unsigned char)*s == ch)
            return (char *)s;   /* also matches the terminator */
        if (*s == 0)
            return NULL;
    }
}

char *strrchr(const char *s, int c)
{
    unsigned char ch = (unsigned char)c;
    const char *last = NULL;

    for (;; s++) {
        if ((unsigned char)*s == ch)
            last = s;
        if (*s == 0)
            return (char *)last;
    }
}

size_t strcspn(const char *s1, const char *s2)
{
    const char *p = s1;

    for (; *p; p++) {
        const char *q;

        for (q = s2; *q; q++) {
            if (*q == *p)
                return (size_t)(p - s1);
        }
    }
    return (size_t)(p - s1);
}

char *strpbrk(const char *s1, const char *s2)
{
    for (; *s1; s1++) {
        const char *q;

        for (q = s2; *q; q++) {
            if (*q == *s1)
                return (char *)s1;
        }
    }
    return NULL;
}

size_t strspn(const char *s1, const char *s2)
{
    const char *p = s1;

    for (; *p; p++) {
        const char *q;
        int found = 0;

        for (q = s2; *q; q++) {
            if (*q == *p) {
                found = 1;
                break;
            }
        }
        if (!found)
            break;
    }
    return (size_t)(p - s1);
}

char *strstr(const char *s1, const char *s2)
{
    if (*s2 == 0)
        return (char *)s1;      /* empty needle matches the start */
    for (; *s1; s1++) {
        const char *h = s1;
        const char *n = s2;

        while (*h && *h == *n) {
            h++;
            n++;
        }
        if (*n == 0)
            return (char *)s1;
    }
    return NULL;
}

/* The delimiter scan state of strtok.  The library is single-threaded. */
static char *strtok_save;

char *strtok(char *restrict s1, const char *restrict s2)
{
    if (s1 == NULL && (s1 = strtok_save) == NULL)
        return NULL;
    s1 += strspn(s1, s2);       /* skip leading delimiters */
    if (*s1 == 0) {
        strtok_save = NULL;
        return NULL;
    }
    strtok_save = s1 + strcspn(s1, s2);
    if (*strtok_save)
        *strtok_save++ = 0;
    else
        strtok_save = NULL;
    return s1;
}

/* ---------------- 7.26.6 Miscellaneous functions ---------------- */

void *memset(void *s, int c, size_t n)
{
    unsigned char *d = s;
    unsigned char b = (unsigned char)c;

    while (n--)
        *d++ = b;
    return s;
}

void *memset_explicit(void *s, int c, size_t n)
{
    volatile unsigned char *d = s;
    unsigned char b = (unsigned char)c;

    while (n--)                 /* volatile: the store must not be elided */
        *d++ = b;
    return s;
}

size_t strlen(const char *s)
{
    const char *p = s;

    while (*p)
        p++;
    return (size_t)(p - s);
}
