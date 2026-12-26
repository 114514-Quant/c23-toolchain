// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.decl.typeof-unqual lang.std.c23-kw-as-ident
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
int x = 1;
typeof_unqual(int) y = 2;
int main(void){ return x+y-3; }
