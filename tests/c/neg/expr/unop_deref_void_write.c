// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// indirection on a pointer to void (write)
int main(void) { void *p; *p = 1; return 0; }
