// FEATURES: lang.decl.static-assert
// MODE: compile-fail
// C23 6.7.12 + 6.6: 1/0 is not a constant expression at all, so the static
// assertion cannot be satisfied.
// ORACLE: clang
_Static_assert(1 / 0, "division by zero is not constant");
int main(void) { return 0; }
