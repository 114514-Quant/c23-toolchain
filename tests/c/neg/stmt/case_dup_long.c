// FEATURES: lang.diag.case-dup
// MODE: compile-fail
// duplicate case values differing only in suffix
int main(void) { int x = 1; switch (x) { case 1: break; case 1L: break; } return 0; }
