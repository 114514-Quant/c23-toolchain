// FEATURES: lang.decl.static-assert
// MODE: compile-fail
// C23 6.7.12: the grammar allows at most a constant-expression and one
// string-literal; three operands are a syntax violation.
// ORACLE: clang
_Static_assert(1, "a", "b");
int main(void) { return 0; }
