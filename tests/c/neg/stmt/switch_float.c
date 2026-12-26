// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// switch on a floating condition
int main(void) { double d = 1.0; switch (d) { case 1: break; } return 0; }
