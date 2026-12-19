/* wstr.c — <wchar.h> wide-character string and memory functions plus
 * wcsftime. lean-c23 W2-LIBC-WCHAR.
 *
 * "C" collation is by code unit (docs/DESIGN.md §2), so wcscoll is wcscmp
 * and wcsxfrm copies the string unchanged.
 */
#include <wchar.h>
#include <time.h>

size_t wcslen(const wchar_t *s) {
    size_t n = 0;
    while (s[n])
        n++;
    return n;
}

wchar_t *wcscpy(wchar_t *restrict s1, const wchar_t *restrict s2) {
    wchar_t *d = s1;
    while ((*d++ = *s2++) != 0)
        ;
    return s1;
}

wchar_t *wcsncpy(wchar_t *restrict s1, const wchar_t *restrict s2, size_t n) {
    size_t i = 0;
    for (; i < n && s2[i] != L'\0'; i++)
        s1[i] = s2[i];
    for (; i < n; i++)
        s1[i] = L'\0';
    return s1;
}

wchar_t *wmemcpy(wchar_t *restrict s1, const wchar_t *restrict s2, size_t n) {
    size_t i;
    for (i = 0; i < n; i++)
        s1[i] = s2[i];
    return s1;
}

wchar_t *wmemmove(wchar_t *s1, const wchar_t *s2, size_t n) {
    size_t i;
    if (s1 < s2) {
        for (i = 0; i < n; i++)
            s1[i] = s2[i];
    } else if (s1 > s2) {
        for (i = n; i > 0; i--)
            s1[i - 1] = s2[i - 1];
    }
    return s1;
}

wchar_t *wcscat(wchar_t *restrict s1, const wchar_t *restrict s2) {
    wchar_t *d = s1 + wcslen(s1);
    while ((*d++ = *s2++) != 0)
        ;
    return s1;
}

wchar_t *wcsncat(wchar_t *restrict s1, const wchar_t *restrict s2, size_t n) {
    wchar_t *d = s1 + wcslen(s1);
    size_t i = 0;
    while (i < n && s2[i] != L'\0')
        *d++ = s2[i++];
    *d = L'\0';
    return s1;
}

int wcscmp(const wchar_t *s1, const wchar_t *s2) {
    while (*s1 == *s2 && *s1 != L'\0') {
        s1++;
        s2++;
    }
    return (*s1 > *s2) - (*s1 < *s2);
}

int wcsncmp(const wchar_t *s1, const wchar_t *s2, size_t n) {
    size_t i = 0;
    while (i < n && s1[i] == s2[i] && s1[i] != L'\0')
        i++;
    if (i == n)
        return 0;
    return (s1[i] > s2[i]) - (s1[i] < s2[i]);
}

int wmemcmp(const wchar_t *s1, const wchar_t *s2, size_t n) {
    size_t i;
    for (i = 0; i < n; i++) {
        if (s1[i] != s2[i])
            return (s1[i] > s2[i]) - (s1[i] < s2[i]);
    }
    return 0;
}

int wcscoll(const wchar_t *s1, const wchar_t *s2) {
    return wcscmp(s1, s2);
}

size_t wcsxfrm(wchar_t *restrict s1, const wchar_t *restrict s2, size_t n) {
    size_t len = wcslen(s2);
    if (n > 0) {
        size_t i;
        for (i = 0; i + 1 < n && s2[i] != L'\0'; i++)
            s1[i] = s2[i];
        s1[i] = L'\0';
    }
    return len;
}

wchar_t *wcschr(const wchar_t *s, wchar_t c) {
    for (;; s++) {
        if (*s == c)
            return (wchar_t *)s;
        if (*s == L'\0')
            return NULL;
    }
}

wchar_t *wcsrchr(const wchar_t *s, wchar_t c) {
    const wchar_t *last = NULL;
    for (;; s++) {
        if (*s == c)
            last = s;
        if (*s == L'\0')
            return (wchar_t *)last;
    }
}

wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t n) {
    size_t i;
    for (i = 0; i < n; i++) {
        if (s[i] == c)
            return (wchar_t *)(s + i);
    }
    return NULL;
}

size_t wcsspn(const wchar_t *s1, const wchar_t *s2) {
    size_t n = 0;
    for (; s1[n] != L'\0'; n++) {
        const wchar_t *a;
        for (a = s2; *a != L'\0' && *a != s1[n]; a++)
            ;
        if (*a == L'\0')
            return n;
    }
    return n;
}

size_t wcscspn(const wchar_t *s1, const wchar_t *s2) {
    size_t n = 0;
    for (; s1[n] != L'\0'; n++) {
        const wchar_t *a;
        for (a = s2; *a != L'\0' && *a != s1[n]; a++)
            ;
        if (*a != L'\0')
            return n; /* s1[n] is in s2: the segment ends here */
    }
    return n;
}

wchar_t *wcspbrk(const wchar_t *s1, const wchar_t *s2) {
    size_t skip = wcscspn(s1, s2);
    if (s1[skip] == L'\0')
        return NULL;
    return (wchar_t *)(s1 + skip);
}

wchar_t *wcsstr(const wchar_t *s1, const wchar_t *s2) {
    if (*s2 == L'\0')
        return (wchar_t *)s1;
    for (; *s1 != L'\0'; s1++) {
        const wchar_t *a = s1, *b = s2;
        while (*b != L'\0' && *a == *b) {
            a++;
            b++;
        }
        if (*b == L'\0')
            return (wchar_t *)s1;
    }
    return NULL;
}

wchar_t *wcstok(wchar_t *restrict s1, const wchar_t *restrict s2,
                wchar_t **restrict ptr) {
    wchar_t *s;

    if (s1 == NULL) {
        s = *ptr;
        if (s == NULL)
            return NULL;
    } else {
        s = s1;
    }
    while (*s != L'\0' && wcschr(s2, *s) != NULL)
        s++;
    if (*s == L'\0') {
        *ptr = s;
        return NULL;
    }
    s1 = s;
    while (*s != L'\0' && wcschr(s2, *s) == NULL)
        s++;
    if (*s == L'\0') {
        *ptr = s;
    } else {
        *s = L'\0';
        *ptr = s + 1;
    }
    return s1;
}

wchar_t *wmemset(wchar_t *s, wchar_t c, size_t n) {
    size_t i;
    for (i = 0; i < n; i++)
        s[i] = c;
    return s;
}

/* ------------------------------------------------------------------ */
/* wcsftime — "C" locale time formatting                               */

static const char *const wf_wday[7] = {"Sunday",    "Monday",  "Tuesday",
                                       "Wednesday", "Thursday", "Friday",
                                       "Saturday"};
static const char *const wf_mon[12] = {"January",   "February", "March",
                                       "April",     "May",      "June",
                                       "July",      "August",   "September",
                                       "October",   "November", "December"};

/* Append a narrow string as wide characters; 0 when the buffer is full. */
static int wf_put(wchar_t *s, size_t max, size_t *n, const char *t) {
    while (*t != '\0') {
        if (*n + 1 >= max)
            return 0;
        s[(*n)++] = (wchar_t)(unsigned char)*t++;
    }
    return 1;
}

/* Append v zero-padded to at least `width` digits. */
static int wf_num(wchar_t *s, size_t max, size_t *n, long v, int width) {
    char buf[24];
    int i = 0, neg = v < 0;
    unsigned long u = neg ? -(unsigned long)v : (unsigned long)v;

    do {
        buf[i++] = (char)('0' + u % 10);
        u /= 10;
    } while (u != 0);
    while (i < width)
        buf[i++] = '0';
    if (neg)
        buf[i++] = '-';
    while (i > 0) {
        if (*n + 1 >= max)
            return 0;
        s[*n] = (wchar_t)(unsigned char)buf[--i];
        (*n)++;
    }
    return 1;
}

size_t wcsftime(wchar_t *restrict s, size_t maxsize,
                const wchar_t *restrict format, const struct tm *restrict tm) {
    size_t n = 0;
    const wchar_t *f;

    if (maxsize == 0)
        return 0;
    for (f = format; *f != L'\0'; f++) {
        if (*f != L'%') {
            if (n + 1 >= maxsize)
                return 0;
            s[n++] = *f;
            continue;
        }
        f++;
        switch (*f) {
        case L'A':
            if (!wf_put(s, maxsize, &n, wf_wday[tm->tm_wday % 7]))
                return 0;
            break;
        case L'a': {
            char ab[4];
            const char *w = wf_wday[tm->tm_wday % 7];
            ab[0] = w[0];
            ab[1] = w[1];
            ab[2] = w[2];
            ab[3] = '\0';
            if (!wf_put(s, maxsize, &n, ab))
                return 0;
            break;
        }
        case L'B':
            if (!wf_put(s, maxsize, &n, wf_mon[tm->tm_mon % 12]))
                return 0;
            break;
        case L'b': {
            char ab[4];
            const char *m = wf_mon[tm->tm_mon % 12];
            ab[0] = m[0];
            ab[1] = m[1];
            ab[2] = m[2];
            ab[3] = '\0';
            if (!wf_put(s, maxsize, &n, ab))
                return 0;
            break;
        }
        case L'd':
            if (!wf_num(s, maxsize, &n, tm->tm_mday, 2))
                return 0;
            break;
        case L'H':
            if (!wf_num(s, maxsize, &n, tm->tm_hour, 2))
                return 0;
            break;
        case L'I':
            if (!wf_num(s, maxsize, &n,
                        tm->tm_hour % 12 == 0 ? 12 : tm->tm_hour % 12, 2))
                return 0;
            break;
        case L'm':
            if (!wf_num(s, maxsize, &n, tm->tm_mon + 1, 2))
                return 0;
            break;
        case L'M':
            if (!wf_num(s, maxsize, &n, tm->tm_min, 2))
                return 0;
            break;
        case L'p':
            if (!wf_put(s, maxsize, &n, tm->tm_hour < 12 ? "AM" : "PM"))
                return 0;
            break;
        case L'S':
            if (!wf_num(s, maxsize, &n, tm->tm_sec, 2))
                return 0;
            break;
        case L'w':
            if (!wf_num(s, maxsize, &n, tm->tm_wday, 1))
                return 0;
            break;
        case L'y':
            if (!wf_num(s, maxsize, &n, tm->tm_year % 100, 2))
                return 0;
            break;
        case L'Y':
            if (!wf_num(s, maxsize, &n, tm->tm_year + 1900, 4))
                return 0;
            break;
        case L'x':
            /* "%x" is "%m/%d/%y" in the "C" locale, matching strftime */
            if (!wf_num(s, maxsize, &n, tm->tm_mon + 1, 2) ||
                !wf_put(s, maxsize, &n, "/") ||
                !wf_num(s, maxsize, &n, tm->tm_mday, 2) ||
                !wf_put(s, maxsize, &n, "/") ||
                !wf_num(s, maxsize, &n, tm->tm_year % 100, 2))
                return 0;
            break;
        case L'X':
            if (!wf_num(s, maxsize, &n, tm->tm_hour, 2) ||
                !wf_put(s, maxsize, &n, ":") ||
                !wf_num(s, maxsize, &n, tm->tm_min, 2) ||
                !wf_put(s, maxsize, &n, ":") ||
                !wf_num(s, maxsize, &n, tm->tm_sec, 2))
                return 0;
            break;
        case L'%':
            if (n + 1 >= maxsize)
                return 0;
            s[n++] = L'%';
            break;
        case L'\0':
            f--;
            break;
        default:
            if (n + 2 >= maxsize)
                return 0;
            s[n++] = L'%';
            s[n++] = *f;
            break;
        }
    }
    if (n + 1 >= maxsize)
        return 0;
    s[n] = L'\0';
    return n;
}
