// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.decl.static-assert-nomsg
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
_Static_assert(1);
int main(void){ return 0; }
