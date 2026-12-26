/* wfmt.h — wide -> narrow format translation shared by the wide printf and
 * scanf front ends (libc/src/wchar/). lean-c23 W2-LIBC-WCHAR.
 *
 * The shared __wformat core (libc/src/printf) and the scanf core work on
 * narrow format strings.  In the wide functions the argument types behind
 * each conversion are the same as in the narrow ones except for a bare %c,
 * whose argument is a wint_t holding a wide character: it becomes %lc so
 * the core converts the character to/from UTF-8.
 */
#ifndef _C23_WFMT_H
#define _C23_WFMT_H

#include <stddef.h>
#include <stdlib.h>
#include <wchar.h>
#include "utf8.h"

/* Copy the wide format wfmt into dst as the narrow form.  dst must hold at
 * least 5 * wcslen(wfmt) + 2 bytes.  Returns the narrow length. */
static size_t wfmt_translate(char *dst, const wchar_t *wfmt) {
    size_t i = 0, o = 0;
    int lmod = 0;

    while (wfmt[i] != L'\0') {
        unsigned wc = (unsigned)wfmt[i];
        if (wc != (unsigned)L'%') { /* literal character, as UTF-8 */
            if (wc < 0x80u) {
                dst[o++] = (char)wc;
            } else {
                char tmp[4];
                int nb = utf8_put(tmp, wc), k;
                if (nb == 0) {
                    dst[o++] = '?';
                } else {
                    for (k = 0; k < nb; k++)
                        dst[o++] = tmp[k];
                }
            }
            i++;
            continue;
        }
        dst[o++] = '%';
        i++;
        if (wfmt[i] == L'\0')
            break;
        lmod = 0;
        for (;;) {
            unsigned c = (unsigned)wfmt[i];
            if (c == (unsigned)L'w') { /* wN / wfN length modifiers */
                dst[o++] = 'w';
                i++;
                if (wfmt[i] == L'f') {
                    dst[o++] = 'f';
                    i++;
                }
                while (wfmt[i] >= L'0' && wfmt[i] <= L'9') {
                    dst[o++] = (char)wfmt[i];
                    i++;
                }
                continue;
            }
            if (c == (unsigned)L'-' || c == (unsigned)L'+' ||
                c == (unsigned)L' ' || c == (unsigned)L'#' ||
                c == (unsigned)L'0' || c == (unsigned)L'\'' ||
                c == (unsigned)L'.' || c == (unsigned)L'*' ||
                (c >= (unsigned)L'0' && c <= (unsigned)L'9') ||
                c == (unsigned)L'h' || c == (unsigned)L'l' ||
                c == (unsigned)L'j' || c == (unsigned)L'z' ||
                c == (unsigned)L't' || c == (unsigned)L'L' ||
                c == (unsigned)L'H' || c == (unsigned)L'D') {
                if (c == (unsigned)L'l')
                    lmod = 1;
                dst[o++] = (char)c;
                i++;
                continue;
            }
            /* the conversion character itself */
            if (c == (unsigned)L'c' && !lmod)
                dst[o++] = 'l'; /* wide %c takes a wint_t: convert to UTF-8 */
            dst[o++] = (char)c;
            i++;
            break;
        }
    }
    dst[o] = '\0';
    return o;
}

/* Get a buffer of need bytes: use stackbuf (cap bytes) when it is large
 * enough, else malloc.  *heapp receives NULL or the heap pointer to free
 * after use.  Returns NULL only when malloc failed. */
static char *wfmt_buf(char *stackbuf, size_t cap, size_t need, char **heapp) {
    *heapp = NULL;
    if (need <= cap)
        return stackbuf;
    *heapp = (char *)malloc(need);
    return *heapp;
}

#endif /* _C23_WFMT_H */
