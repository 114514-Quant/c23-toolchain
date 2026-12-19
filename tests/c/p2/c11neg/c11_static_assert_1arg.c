// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.decl.static-assert-nomsg
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
_Static_assert(1);
int main(void){ return 0; }
