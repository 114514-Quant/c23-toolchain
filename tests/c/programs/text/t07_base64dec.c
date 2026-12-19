// FEATURES: lang.prog.text lang.expr.bitwise lang.stmt.switch
// MODE: run
// EXIT: 0
// STDIN: t07_base64dec.in
// ORACLE: none
// Base64 decoder (RFC 4648): decodes stdin, ignoring '\n' and '\r', and writes
// the decoded bytes to stdout. '=' may only pad the final group (one or two
// characters). Any other invalid input prints "ERR" and exits 1.
#include <stdio.h>

static int val(int c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

int main(void) {
    unsigned v = 0;
    int bits = 0, c, done = 0;
    while ((c = getchar()) != EOF) {
        if (c == '\n' || c == '\r') continue;
        if (done) {
            if (c == '=') continue; /* second padding character */
            printf("ERR\n");
            return 1;
        }
        if (c == '=') {
            /* full bytes were emitted incrementally; '=' is legal only as
               padding of the final group after 2 or 3 data characters
               (2 or 4 leftover bits) */
            if (bits == 2 || bits == 4) {
                done = 1;
            } else {
                printf("ERR\n");
                return 1;
            }
            continue;
        }
        {
            int d = val(c);
            if (d < 0) { printf("ERR\n"); return 1; }
            v = (v << 6) | (unsigned)d;
            bits += 6;
            if (bits >= 8) {
                bits -= 8;
                putchar((int)((v >> bits) & 0xff));
            }
        }
    }
    if (!done && bits != 0) { printf("ERR\n"); return 1; }
    return 0;
}
