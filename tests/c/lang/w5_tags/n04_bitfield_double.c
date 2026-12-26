// FEATURES: lang.decl.bitfield lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
struct S { double d : 3; }; /* 6.7.2.1p4: bit-field type shall be an integer type */
int main(void) { return 0; }
