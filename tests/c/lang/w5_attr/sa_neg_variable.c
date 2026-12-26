// FEATURES: lang.decl.static-assert
// MODE: compile-fail
// C23 6.7.12 + 6.6: the constant-expression shall be an integer constant
// expression; an object is not a constant expression.
// ORACLE: clang
_Static_assert(x, "not a constant expression");
int x;
int main(void) { return 0; }
