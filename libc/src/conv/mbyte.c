/* mblen / mbtowc / wctomb / mbstowcs / wcstombs — multibyte (UTF-8) support.
 *
 * The only supported locale is "C" with UTF-8 as the multibyte encoding
 * (docs/DESIGN.md §2); wchar_t is UTF-32.  The encoding is stateless, so the
 * "state" inquiries (s == NULL) return 0 = "not state-dependent".
 *
 * UTF-8 validation is strict: overlong forms, UTF-16 surrogates (U+D800..
 * U+DFFF) and code points above U+10FFFF are rejected, as are 5+ byte forms.
 */
#include <stdlib.h>
#include <stddef.h>

#define UTF8_MAX 4

/* Decode one UTF-8 character from s (at most n bytes available).
 * Returns the byte count (1..4), 0 for the null character, or -1 for an
 * invalid/incomplete sequence.  *cp receives the code point when non-NULL. */
static int utf8_decode(const char *s, size_t n, unsigned *cp) {
    unsigned char b0;
    int len, i;
    unsigned v;

    if (n == 0) return -1;
    b0 = (unsigned char)s[0];
    if (b0 == 0) {
        if (cp) *cp = 0;
        return 0;
    }
    if (b0 < 0x80) {
        if (cp) *cp = b0;
        return 1;
    }
    if (b0 >= 0xC2 && b0 <= 0xDF) {
        len = 2;
        v = b0 & 0x1Fu;
    } else if (b0 >= 0xE0 && b0 <= 0xEF) {
        len = 3;
        v = b0 & 0x0Fu;
    } else if (b0 >= 0xF0 && b0 <= 0xF4) {
        len = 4;
        v = b0 & 0x07u;
    } else {
        return -1; /* continuation byte as lead, C0/C1 overlong, F5..FF */
    }
    if ((size_t)len > n) return -1; /* incomplete */
    for (i = 1; i < len; i++) {
        unsigned char bi = (unsigned char)s[i];
        if ((bi & 0xC0) != 0x80) return -1;
        v = (v << 6) | (bi & 0x3Fu);
    }
    /* reject overlong forms, surrogates and > U+10FFFF */
    if (len == 3 && v < 0x800) return -1;
    if (len == 4 && v < 0x10000) return -1;
    if (v >= 0xD800 && v <= 0xDFFF) return -1;
    if (v > 0x10FFFF) return -1;
    if (cp) *cp = v;
    return len;
}

/* Encode cp as UTF-8 into s (UTF8_MAX bytes of space required).
 * Returns the byte count or -1 if cp has no UTF-8 encoding. */
static int utf8_encode(char *s, unsigned cp) {
    if (cp < 0x80) {
        s[0] = (char)cp;
        return 1;
    }
    if (cp < 0x800) {
        s[0] = (char)(0xC0 | (cp >> 6));
        s[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp >= 0xD800 && cp <= 0xDFFF) return -1; /* surrogate */
    if (cp < 0x10000) {
        s[0] = (char)(0xE0 | (cp >> 12));
        s[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        s[2] = (char)(0x80 | (cp & 0x3F));
        return 3;
    }
    if (cp <= 0x10FFFF) {
        s[0] = (char)(0xF0 | (cp >> 18));
        s[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
        s[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
        s[3] = (char)(0x80 | (cp & 0x3F));
        return 4;
    }
    return -1;
}

int mblen(const char *s, size_t n) {
    if (s == NULL) return 0; /* not state-dependent */
    return utf8_decode(s, n, NULL);
}

int mbtowc(wchar_t *restrict pwc, const char *restrict s, size_t n) {
    unsigned cp = 0;
    int r;
    if (s == NULL) return 0; /* not state-dependent */
    r = utf8_decode(s, n, &cp);
    if (r > 0 && pwc) *pwc = (wchar_t)cp;
    else if (r == 0 && pwc) *pwc = 0;
    return r;
}

int wctomb(char *s, wchar_t wchar) {
    if (s == NULL) return 0; /* not state-dependent */
    return utf8_encode(s, (unsigned)wchar);
}

size_t mbstowcs(wchar_t *restrict pwcs, const char *restrict s, size_t n) {
    size_t i = 0;
    if (s == NULL) return (size_t)-1;
    while (i < n) {
        unsigned cp = 0;
        int r = utf8_decode(s, (size_t)UTF8_MAX, &cp);
        if (r < 0) return (size_t)-1;
        if (r == 0) { /* null character: store if room, not counted */
            if (pwcs) pwcs[i] = 0;
            return i;
        }
        if (pwcs) pwcs[i] = (wchar_t)cp;
        s += r;
        i++;
    }
    return i;
}

size_t wcstombs(char *restrict s, const wchar_t *restrict pwcs, size_t n) {
    size_t used = 0;
    if (pwcs == NULL) return (size_t)-1;
    for (;;) {
        char buf[UTF8_MAX];
        int r = utf8_encode(buf, (unsigned)*pwcs);
        if (r < 0) return (size_t)-1;
        if (r == 1 && buf[0] == 0) { /* terminating null: store if room */
            if (s && used < n) s[used] = 0;
            return used;
        }
        if ((size_t)r > n - used) return used; /* would not fit: stop */
        if (s) {
            int i;
            for (i = 0; i < r; i++) s[used + i] = buf[i];
        }
        used += (size_t)r;
        pwcs++;
    }
}
