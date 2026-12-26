// FEATURES: lang.decl.static-assert
// MODE: compile-fail
// C23 6.6: constant expressions shall not contain the comma operator, so this
// static assertion violates the constraint on the controlling expression.
// ORACLE: clang
_Static_assert((1, 2), "comma operator is not allowed");
int main(void) { return 0; }
