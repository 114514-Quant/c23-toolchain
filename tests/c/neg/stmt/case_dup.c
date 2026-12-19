// FEATURES: lang.diag.case-dup
// MODE: compile-fail
// duplicate case value
int main(void) { int x = 1; switch (x) { case 1: break; case 1: break; } return 0; }
