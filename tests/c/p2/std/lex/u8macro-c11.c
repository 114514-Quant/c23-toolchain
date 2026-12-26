// FEATURES: lang.std.c11-mode lang.lex.char-prefix
// CFLAGS: -std=c11
// In C11/C17 u8'...' is the identifier u8 followed by the character constant 'a'
// (u8 character constants are a C23 feature), so a macro named u8 participates.
#include <stdio.h>
#define u8 100+
int main(void){ printf("%d\n", u8'a'); return 0; }
