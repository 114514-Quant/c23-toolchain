// FEATURES: lang.diag.break-outside
// MODE: compile-fail
// break inside a plain nested block
int main(void) { { { break; } } return 0; }
