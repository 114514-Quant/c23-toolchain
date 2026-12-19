// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.std.c23-kw-as-ident lang.decl.static-assert
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
static_assert(1, "ok");
int main(void){ return 0; }
