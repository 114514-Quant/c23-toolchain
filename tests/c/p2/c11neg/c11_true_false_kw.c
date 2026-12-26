// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.lex.predef-constants lang.std.c23-kw-as-ident
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
int main(void){ int x = true; int y = false; return x-y-1; }
