// FEATURES: lang.diag.static-assert
// MODE: compile-fail
// 6.7.11 - a failing static assertion inside a block
int main(void) { _Static_assert(0, "zero"); return 0; }
