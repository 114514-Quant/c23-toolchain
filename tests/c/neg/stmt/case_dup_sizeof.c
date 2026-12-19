// FEATURES: lang.diag.case-dup
// MODE: compile-fail
// duplicate case values via sizeof
int main(void) { int x = 1; switch (x) { case sizeof(int): break; case 4: break; } return 0; }
