// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// bitwise complement of a pointer
int main(void) { int *p; return (int)~p; }
