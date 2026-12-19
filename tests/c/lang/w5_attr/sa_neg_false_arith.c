// FEATURES: lang.decl.static-assert
// MODE: compile-fail
// C23 6.7.12: the constant-expression evaluates to zero, so the program is
// ill-formed even though the expression is a valid integer constant expression.
// ORACLE: clang
_Static_assert(2 + 2 == 5, "false arithmetic must fail");
int main(void) { return 0; }
