// FEATURES: lang.type.bitint
// MODE: compile-fail
// ORACLE: none
// DIAG: '_Atomic' is not supported for wide _BitInt
// _Atomic-qualified wide _BitInt is rejected.
_Atomic _BitInt(128) x = 0;
int main(void) { return 0; }
