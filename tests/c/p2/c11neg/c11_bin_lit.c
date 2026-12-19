// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.lex.int-bin
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
int x = 0b101;
int main(void){ return x-5; }
