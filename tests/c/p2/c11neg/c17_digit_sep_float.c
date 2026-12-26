// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.lex.digit-sep
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
double d = 1'0.5;
int main(void){ return d==0.0; }
