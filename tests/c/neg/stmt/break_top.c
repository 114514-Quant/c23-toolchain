// FEATURES: lang.diag.break-outside
// MODE: compile-fail
// break at the top level of a function body
int main(void) { break; return 0; }
