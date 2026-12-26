// FEATURES: lang.diag.break-outside
// MODE: compile-fail
// break outside a loop or switch statement
int main(void) { if (1) { break; } return 0; }
