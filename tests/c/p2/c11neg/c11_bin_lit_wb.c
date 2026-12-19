// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.lex.bitint-suffix lang.lex.int-bin
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
unsigned long long x = 0b101wb;
int main(void){ return (int)x-5; }
