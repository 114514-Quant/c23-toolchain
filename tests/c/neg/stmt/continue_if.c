// FEATURES: lang.diag.break-outside
// MODE: compile-fail
// continue outside a loop
int main(void) { if (1) { continue; } return 0; }
