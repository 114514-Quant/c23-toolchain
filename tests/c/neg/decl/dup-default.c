// FEATURES: lang.diag.case-dup
// MODE: compile-fail
// 6.8.5.3 - at most one default label per switch
int f(int v) { switch (v) { default: break; default: break; } return 0; }
