// FEATURES: lang.lex.int-dec
// MODE: compile-fail
// C23 6.4.4.1: no integer type can represent 2^64; the constant is ill-formed.
unsigned long long x = 18446744073709551616;
int main(void) { return (int)x; }
