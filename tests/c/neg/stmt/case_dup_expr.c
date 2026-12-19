// FEATURES: lang.diag.case-dup
// MODE: compile-fail
// duplicate case values via constant expression
int main(void) { int x = 1; switch (x) { case 1: break; case 2 - 1: break; } return 0; }
