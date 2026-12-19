/* utf8.h — shared strict UTF-8 codec for the wchar/uchar modules (lean-c23
 * W2-LIBC-WCHAR). The only locale is "C" with UTF-8 as the multibyte
 * encoding and wchar_t = UTF-32 (docs/DESIGN.md §2).
 *
 * Validation is strict: overlong forms, UTF-16 surrogates (U+D800..U+DFFF)
 * and code points above U+10FFFF are rejected, as are 5+ byte forms.
 *
 * The restartable decoders keep their progress in the caller-visible
 * mbstate_t (include/wchar.h): __c23_count is 0 in the initial state,
 * 4 + (continuation bytes still needed) right after a lead byte, and the
 * number of continuation bytes still needed afterwards; __c23_value
 * holds the bits accumulated so far (and the lead byte itself until the
 * first continuation byte arrives).  Each function family documents its
 * own use of the two fields.
 */
#ifndef _C23_WCHAR_UTF8_H
#define _C23_WCHAR_UTF8_H

/* Lead byte of a UTF-8 sequence -> total length (1..4), or 0 if b0 cannot
 * start a well-formed sequence (continuation byte, 0xC0/0xC1 overlong,
 * 0xF5..0xFF). */
static inline int utf8_lead_len(unsigned char b0) {
    if (b0 < 0x80) return 1;
    if (b0 >= 0xC2 && b0 <= 0xDF) return 2;
    if (b0 >= 0xE0 && b0 <= 0xEF) return 3;
    if (b0 >= 0xF0 && b0 <= 0xF4) return 4;
    return 0;
}

/* Feed one byte into a restartable UTF-8 decoder.
 * state: *count as described in the file header, *acc = accumulated bits
 * (plus the lead byte, before the first continuation byte).
 * Returns: 1  the byte completed a character (final value in *cp)
 *          0  the byte was consumed, sequence still incomplete
 *         -1  the byte is invalid in this position (EILSEQ)
 * On completion the final code point is validated (overlong, surrogate,
 * > U+10FFFF) and *count is left at 0. */
static inline int utf8_step(unsigned b, unsigned *count, unsigned *acc,
                            unsigned *cp) {
    if (*count == 0) {
        int len = utf8_lead_len((unsigned char)b);
        if (len == 0)
            return -1;
        if (len == 1) { /* single-byte character (including the null) */
            *cp = b & 0x7Fu;
            return 1;
        }
        /* Stash the lead byte above the payload: the first continuation
         * byte is range-checked against it, which rejects overlong
         * forms, surrogates and code points above U+10FFFF up front. */
        *acc = (b << 24) |
               (b & (len == 2 ? 0x1Fu : len == 3 ? 0x0Fu : 0x07u));
        *count = (unsigned)(len + 3); /* 4 + (len - 1) */
        return 0;
    }
    if ((b & 0xC0) != 0x80) {
        *count = 0;
        return -1;
    }
    if (*count >= 4) { /* first continuation: check the lead's range */
        unsigned lead = *acc >> 24;
        unsigned lo = 0x80, hi = 0xBF;
        if (lead == 0xE0u)
            lo = 0xA0; /* no overlong three-byte forms */
        else if (lead == 0xEDu)
            hi = 0x9F; /* no surrogates */
        else if (lead == 0xF0u)
            lo = 0x90; /* no overlong four-byte forms */
        else if (lead == 0xF4u)
            hi = 0x8F; /* nothing above U+10FFFF */
        if (b < lo || b > hi) {
            *count = 0;
            return -1;
        }
        *acc &= 0x00FFFFFFu; /* drop the lead byte */
        *count -= 4;
    }
    *acc = (*acc << 6) | (b & 0x3Fu);
    if (--*count == 0) {
        unsigned v = *acc;
        if (v < 0x80 || (v >= 0xD800 && v <= 0xDFFF) || v > 0x10FFFF)
            return -1; /* overlong, surrogate or out of range */
        *cp = v;
        return 1;
    }
    return 0;
}

/* Encode cp as UTF-8 into s (up to 4 bytes).
 * Returns the byte count, or 0 if cp has no UTF-8 encoding. */
static inline int utf8_put(char *s, unsigned cp) {
    if (cp < 0x80) {
        s[0] = (char)cp;
        return 1;
    }
    if (cp < 0x800) {
        s[0] = (char)(0xC0 | (cp >> 6));
        s[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp >= 0xD800 && cp <= 0xDFFF)
        return 0; /* surrogate */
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
    return 0;
}

/* Is cp a scalar value (not a surrogate, not above U+10FFFF)? */
static inline int utf8_scalar(unsigned cp) {
    return cp <= 0x10FFFF && (cp < 0xD800 || cp > 0xDFFF);
}

#endif /* _C23_WCHAR_UTF8_H */
