// FEATURES: lang.diag.syntax
// MODE: compile-fail
// default label outside a switch statement
int main(void) { default: ; return 0; }
