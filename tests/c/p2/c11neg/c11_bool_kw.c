// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.std.c23-kw-as-ident
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
bool b = true;
int main(void){ return b?0:1; }
