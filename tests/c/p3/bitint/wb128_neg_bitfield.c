// FEATURES: lang.type.bitint
// MODE: compile-fail
// ORACLE: none
// DIAG: bit-field of wide _BitInt is not supported
// A bit-field of a wide _BitInt (N > 64) is rejected.
struct S { unsigned _BitInt(128) b : 8; };
int main(void) { return 0; }
