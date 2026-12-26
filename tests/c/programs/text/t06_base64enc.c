// FEATURES: lang.prog.text lang.expr.bitwise lang.expr.shift
// MODE: run
// EXIT: 0
// STDIN: t06_base64enc.in
// ORACLE: none
// Base64 encoder (RFC 4648 alphabet A-Z a-z 0-9 + /, '=' padding): encodes all
// of stdin and prints the result wrapped at 64 characters per line.
#include <stdio.h>

static const char alphabet[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

int main(void) {
    unsigned char buf[3];
    int n = 0, col = 0;
    int c;
    while ((c = getchar()) != EOF) {
        buf[n++] = (unsigned char)c;
        if (n == 3) {
            unsigned v = ((unsigned)buf[0] << 16) | ((unsigned)buf[1] << 8) | buf[2];
            putchar(alphabet[(v >> 18) & 63]);
            putchar(alphabet[(v >> 12) & 63]);
            putchar(alphabet[(v >> 6) & 63]);
            putchar(alphabet[v & 63]);
            col += 4;
            n = 0;
            if (col == 64) { putchar('\n'); col = 0; }
        }
    }
    if (n == 1) {
        unsigned v = (unsigned)buf[0] << 16;
        putchar(alphabet[(v >> 18) & 63]);
        putchar(alphabet[(v >> 12) & 63]);
        putchar('=');
        putchar('=');
        col += 4;
    } else if (n == 2) {
        unsigned v = ((unsigned)buf[0] << 16) | ((unsigned)buf[1] << 8);
        putchar(alphabet[(v >> 18) & 63]);
        putchar(alphabet[(v >> 12) & 63]);
        putchar(alphabet[(v >> 6) & 63]);
        putchar('=');
        col += 4;
    }
    if (col > 0) putchar('\n');
    return 0;
}
