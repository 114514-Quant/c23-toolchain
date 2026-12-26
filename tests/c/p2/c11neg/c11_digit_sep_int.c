// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.lex.digit-sep
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
int x = 1'000;
int main(void){ return x-1000; }
