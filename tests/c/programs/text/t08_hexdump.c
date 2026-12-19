// FEATURES: lang.prog.text lang.expr.bitwise lang.stmt.for-decl
// MODE: run
// EXIT: 0
// STDIN: t08_hexdump.in
// ORACLE: none
// Hex dump of stdin, 16 bytes per line:
//   "00000010: 68 65 6c 6c 6f 20 77 6f 72 6c 64 0a 41 42 43 44  |hello world.ABCD|"
// A partial final line keeps its column layout; bytes outside 0x20..0x7e
// print as '.' in the ASCII column.
#include <stdio.h>

int main(void) {
    unsigned char buf[16];
    unsigned long offset = 0;
    int n, i, c;
    for (;;) {
        n = 0;
        while (n < 16 && (c = getchar()) != EOF)
            buf[n++] = (unsigned char)c;
        if (n == 0) break;
        printf("%08lx:", offset);
        for (i = 0; i < 16; i++) {
            if (i < n) printf(" %02x", buf[i]);
            else printf("   ");
        }
        printf("  |");
        for (i = 0; i < n; i++) {
            unsigned char b = buf[i];
            putchar(b >= 0x20 && b <= 0x7e ? (int)b : '.');
        }
        printf("|\n");
        offset += (unsigned long)n;
    }
    return 0;
}
