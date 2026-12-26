// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// case label of floating type
int main(void) { int x = 1; switch (x) { case 1.5: break; } return 0; }
