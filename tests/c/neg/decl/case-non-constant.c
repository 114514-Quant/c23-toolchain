// FEATURES: lang.diag.case-dup
// MODE: compile-fail
// 6.8.5.3 - a case label shall be an integer constant expression
int f(int v) { int n = 1; switch (v) { case n: break; } return 0; }
