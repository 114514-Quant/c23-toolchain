// FEATURES: lang.decl.bitfield lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
struct S { unsigned x : 33; }; /* 6.7.2.1p5: width exceeds the width of unsigned int */
int main(void) { return 0; }
