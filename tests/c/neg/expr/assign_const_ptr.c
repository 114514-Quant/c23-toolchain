// FEATURES: lang.diag.qualifier
// MODE: compile-fail
// reassignment of a const-qualified pointer
int main(void) { int x = 0; int *const p = &x; p = 0; return 0; }
