// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// pointer + floating
int main(void) { int *p; return (int)(p + 1.0); }
