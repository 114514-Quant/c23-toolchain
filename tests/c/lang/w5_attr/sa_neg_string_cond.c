// FEATURES: lang.decl.static-assert
// MODE: compile-fail
// C23 6.7.12 + 6.6: a string literal is an address constant, not an integer
// constant expression, so it cannot control a static assertion.
// ORACLE: clang
_Static_assert("x", "not an integer constant expression");
int main(void) { return 0; }
