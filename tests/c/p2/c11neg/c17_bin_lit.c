// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.lex.int-bin
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
int x = 0b101;
int main(void){ return x-5; }
