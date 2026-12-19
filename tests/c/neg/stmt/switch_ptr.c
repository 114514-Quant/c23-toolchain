// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// switch on a pointer condition
int main(void) { int x = 1, *p = &x; switch (p) { case 0: break; } return 0; }
