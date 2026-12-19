// FEATURES: lang.diag.goto-label
// MODE: compile-fail
// duplicate label definition in one function
int main(void) { a: ; a: ; return 0; }
