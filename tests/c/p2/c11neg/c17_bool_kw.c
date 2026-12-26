// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.std.c23-kw-as-ident
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
bool b = true;
int main(void){ return b?0:1; }
