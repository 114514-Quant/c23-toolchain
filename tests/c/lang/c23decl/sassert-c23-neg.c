// FEATURES: lang.diag.static-assert
// MODE: compile-fail
// ORACLE: gcc
static_assert(0, "boom");
int main(void) { return 0; }
