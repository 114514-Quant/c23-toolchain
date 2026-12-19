// FEATURES: pp.pragma-op
// MODE: compile-fail
// ORACLE: any
// C23 6.10.11p1: the operand of _Pragma shall be a string literal; a character
// constant violates the constraint.
_Pragma('x')
int main(void) { return 0; }
