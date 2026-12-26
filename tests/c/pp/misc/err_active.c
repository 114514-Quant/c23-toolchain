// FEATURES: pp.error
// MODE: compile-fail
// ORACLE: any
/* an active #error directive must fail the translation unit */
#error this translation unit must be rejected
int main(void) { return 0; }
