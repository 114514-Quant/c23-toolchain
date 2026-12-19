// FEATURES: lang.diag.break-outside
// MODE: compile-fail
// 6.8.5.3 - break shall appear only in a loop or switch
int f(void) { break; return 0; }
