// FEATURES: pp.error
// MODE: compile-fail
// ORACLE: any
// C23 6.10.7p1: #error takes no mandatory pp-tokens; a bare #error still
// requires a diagnostic.
#error
int main(void) { return 0; }
