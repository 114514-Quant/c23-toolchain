// MODE: compile-fail
// ORACLE: none
// _Decimal64 cannot be combined with _Complex (C23 6.7.2p3).
_Complex _Decimal64 x;
int main(void) { return 0; }
