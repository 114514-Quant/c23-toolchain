// FEATURES: lang.diag.syntax
// MODE: compile-fail
// case label outside a switch statement
int main(void) { case 1: ; return 0; }
