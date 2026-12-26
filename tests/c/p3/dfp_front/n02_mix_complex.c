// MODE: compile-fail
// ORACLE: none
// decimal and _Complex operands cannot be mixed (C23 6.3.1.8p4).
_Decimal64 a;
float _Complex c;
int main(void) { return (int)(a + c); }
