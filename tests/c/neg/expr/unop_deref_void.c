// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// indirection on a pointer to void (read)
int main(void) { void *p; int x; x = *p; return x; }
