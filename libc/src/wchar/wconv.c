/* wconv.c — <wchar.h> numeric conversions: wcstol / wcstoul / wcstoll /
 * wcstoull / wcstod / wcstof / wcstold. lean-c23 W2-LIBC-WCHAR.
 *
 * The numeric grammar is ASCII-only, so the leading ASCII run of the wide
 * string is copied into a narrow buffer and the narrow implementations
 * (libc/src/conv) do the parsing; the consumed byte count equals the
 * consumed wide-character count, which keeps *endptr exact.  A string whose
 * first wide character is not ASCII cannot start a conversion at all, and
 * the empty copy makes the narrow conversion report exactly that.
 */
#include <stdlib.h>
#include <wchar.h>

/* Copy the leading run of non-null ASCII wide characters of src into a
 * NUL-terminated buffer.  Returns a malloc()ed buffer, or NULL when out of
 * memory. */
static char *wascii_prefix(const wchar_t *src) {
    size_t n = 0, i;
    char *buf;

    while (src[n] > 0 && src[n] < 0x80)
        n++;
    buf = (char *)malloc(n + 1);
    if (buf == NULL)
        return NULL;
    for (i = 0; i < n; i++)
        buf[i] = (char)src[i];
    buf[n] = '\0';
    return buf;
}

/* Prepare the narrow copy of nptr; on failure *endptr is set to nptr. */
static char *wprep(const wchar_t *nptr, wchar_t **endptr) {
    char *buf = wascii_prefix(nptr);
    if (buf == NULL && endptr != NULL)
        *endptr = (wchar_t *)nptr;
    return buf;
}

/* Record the end pointer (wide characters consumed) and free the buffer. */
static void wdone(const wchar_t *nptr, wchar_t **endptr, const char *narrow,
                  const char *end) {
    if (endptr != NULL)
        *endptr = (wchar_t *)nptr + (end - narrow);
    free((void *)narrow);
}

long wcstol(const wchar_t *restrict nptr, wchar_t **restrict endptr, int base) {
    char *narrow = wprep(nptr, endptr);
    char *end;
    long v;

    if (narrow == NULL)
        return 0;
    v = strtol(narrow, &end, base);
    wdone(nptr, endptr, narrow, end);
    return v;
}

unsigned long wcstoul(const wchar_t *restrict nptr, wchar_t **restrict endptr,
                      int base) {
    char *narrow = wprep(nptr, endptr);
    char *end;
    unsigned long v;

    if (narrow == NULL)
        return 0;
    v = strtoul(narrow, &end, base);
    wdone(nptr, endptr, narrow, end);
    return v;
}

long long wcstoll(const wchar_t *restrict nptr, wchar_t **restrict endptr,
                  int base) {
    char *narrow = wprep(nptr, endptr);
    char *end;
    long long v;

    if (narrow == NULL)
        return 0;
    v = strtoll(narrow, &end, base);
    wdone(nptr, endptr, narrow, end);
    return v;
}

unsigned long long wcstoull(const wchar_t *restrict nptr,
                            wchar_t **restrict endptr, int base) {
    char *narrow = wprep(nptr, endptr);
    char *end;
    unsigned long long v;

    if (narrow == NULL)
        return 0;
    v = strtoull(narrow, &end, base);
    wdone(nptr, endptr, narrow, end);
    return v;
}

double wcstod(const wchar_t *restrict nptr, wchar_t **restrict endptr) {
    char *narrow = wprep(nptr, endptr);
    char *end;
    double v;

    if (narrow == NULL)
        return 0.0;
    v = strtod(narrow, &end);
    wdone(nptr, endptr, narrow, end);
    return v;
}

float wcstof(const wchar_t *restrict nptr, wchar_t **restrict endptr) {
    char *narrow = wprep(nptr, endptr);
    char *end;
    float v;

    if (narrow == NULL)
        return 0.0f;
    v = strtof(narrow, &end);
    wdone(nptr, endptr, narrow, end);
    return v;
}

long double wcstold(const wchar_t *restrict nptr, wchar_t **restrict endptr) {
    char *narrow = wprep(nptr, endptr);
    long double v;
    char *end;

    if (narrow == NULL)
        return 0.0L;
    v = strtold(narrow, &end);
    wdone(nptr, endptr, narrow, end);
    return v;
}
