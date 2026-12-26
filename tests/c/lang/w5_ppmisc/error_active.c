// FEATURES: pp.error
// MODE: compile-fail
// ORACLE: any
// C23 6.10.7p1: an active #error directive requires a diagnostic and stops
// translation.
#error this build is not supported
int main(void) { return 0; }
