// MODE: compile-fail
// ORACLE: none
// `dq` is not a decimal floating suffix (only df/dd/dl).
int main(void) { _Decimal32 x = 1.5dq; return 0; }
