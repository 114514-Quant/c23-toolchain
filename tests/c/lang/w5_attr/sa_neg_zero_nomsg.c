// FEATURES: lang.decl.static-assert
// MODE: compile-fail
// C23 6.7.12: a zero-valued constant-expression is ill-formed even without a message.
// ORACLE: clang
_Static_assert(0);
int main(void) { return 0; }
