// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.lex.bitint-suffix lang.lex.int-bin
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
unsigned long long x = 0b101wb;
int main(void){ return (int)x-5; }
