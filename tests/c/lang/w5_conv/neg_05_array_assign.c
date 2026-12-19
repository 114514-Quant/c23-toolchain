// FEATURES: lang.diag.lvalue
// MODE: compile-fail
// ORACLE: any
// neg: array assignment violates 6.5.16.1p1; 6.3.2.1p3 (an array shall
// not be converted to an lvalue)
int main(void) { int a[3] = { 0 }, b[3] = { 0 }; a = b; return a[0]; }
