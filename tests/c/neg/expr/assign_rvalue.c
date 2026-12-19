// FEATURES: lang.diag.lvalue
// MODE: compile-fail
// violates 6.5.16.1: left operand of assignment must be a modifiable lvalue
int main(void) { 1 = 2; return 0; }
