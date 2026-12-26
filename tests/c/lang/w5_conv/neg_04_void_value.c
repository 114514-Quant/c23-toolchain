// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// neg: using the value of a void expression violates 6.3.2.2p1
int main(void) { int x = (void)0; return x; }
