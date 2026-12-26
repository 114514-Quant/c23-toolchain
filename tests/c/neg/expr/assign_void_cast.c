// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
// void cast expression used as a value
int main(void) { int x; x = (void)0; return 0; }
