// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.lex.digit-sep
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
double d = 1'0.5;
int main(void){ return d==0.0; }
