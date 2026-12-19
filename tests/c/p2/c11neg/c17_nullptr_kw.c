// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.lex.predef-constants lang.std.c23-kw-as-ident
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
int main(void){ int *p = 0; p = nullptr; return p==0?0:1; }
