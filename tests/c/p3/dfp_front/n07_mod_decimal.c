// MODE: compile-fail
// ORACLE: none
// decimal floating types support only + - * / and comparisons.
_Decimal32 a, b;
int main(void) { return (int)(a % b); }
