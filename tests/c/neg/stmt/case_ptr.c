// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// case label of pointer type
int main(void) { int x = 1, *p = &x; switch (x) { case p: break; } return 0; }
