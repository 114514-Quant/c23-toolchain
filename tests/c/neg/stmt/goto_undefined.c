// FEATURES: lang.diag.goto-label
// MODE: compile-fail
// goto to a label that is not defined in the function
int main(void) { goto nowhere; return 0; }
