// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.lex.char-prefix
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
int main(void){ unsigned char c = u8'x'; return c-'x'; }
