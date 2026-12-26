// MODE: compile-fail
// ORACLE: none
// `dfl` is not a decimal floating suffix.
int main(void) { _Decimal64 x = 1.5dfl; return 0; }
