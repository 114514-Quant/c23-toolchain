// FEATURES: lang.decl.static-assert
// MODE: compile-fail
// C23 6.7.12: a static assertion whose constant-expression evaluates to zero is a
// constraint violation; the declaration is not valid.
// ORACLE: clang
_Static_assert(0, "zero must fail");
int main(void) { return 0; }
