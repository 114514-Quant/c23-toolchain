// FEATURES: lang.decl.bitfield lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
struct S { unsigned x : -1; }; /* 6.7.2.1p5: width shall be nonnegative */
int main(void) { return 0; }
