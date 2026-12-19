// FEATURES: lang.decl.static-assert
// MODE: compile-fail
// C23 6.7.12 + 6.6: the controlling expression shall be an integer constant
// expression; a floating constant is not one.
// ORACLE: clang
_Static_assert(1.0, "not an integer constant expression");
int main(void) { return 0; }
