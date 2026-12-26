// FEATURES: lang.diag.case-dup
// MODE: compile-fail
// 6.8.5.3 - no two case labels shall have the same value
int f(int v) { switch (v) { case 1: case 1: break; } return 0; }
