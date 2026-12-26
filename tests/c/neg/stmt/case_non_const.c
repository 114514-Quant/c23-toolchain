// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// case label is not an integer constant expression
int main(void) { int x = 1, y = 2; switch (x) { case y: break; } return 0; }
