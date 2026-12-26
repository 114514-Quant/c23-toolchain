// MODE: compile-fail
// ORACLE: none
// _Decimal32 combines with no other type specifier (C23 6.7.2p3).
long _Decimal32 x;
int main(void) { return 0; }
