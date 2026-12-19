// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// 6.8.5.3 - the controlling expression of a switch shall have integer type
int f(void) { switch (1.0) { case 1: break; } return 0; }
