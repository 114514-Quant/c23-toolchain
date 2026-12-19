// FEATURES: lang.decl.static-assert
// MODE: compile-fail
// C23 6.7.12: the optional second operand shall be a string literal;
// an integer literal is a syntax/constraint violation.
// ORACLE: clang
_Static_assert(1, 42);
int main(void) { return 0; }
