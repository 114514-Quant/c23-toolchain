// FEATURES: lang.diag.break-outside
// MODE: compile-fail
// continue at the top level of a function body
int main(void) { continue; return 0; }
