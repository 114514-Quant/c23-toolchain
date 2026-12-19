// FEATURES: lang.diag.break-outside
// MODE: compile-fail
// continue inside a switch that is not inside a loop
int main(void) { int x = 1; switch (x) { case 1: continue; } return 0; }
