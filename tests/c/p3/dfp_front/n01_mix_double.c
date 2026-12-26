// MODE: compile-fail
// ORACLE: none
// decimal and standard floating operands cannot be mixed (C23 6.3.1.8p4).
_Decimal32 a;
double b;
int main(void) { return (int)(a + b); }
