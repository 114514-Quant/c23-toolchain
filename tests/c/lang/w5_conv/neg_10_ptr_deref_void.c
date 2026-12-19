// FEATURES: lang.expr.addr-deref lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// neg: *p where p is void* violates 6.5.3.2p2 (pointer-to-object type)
int main(void) { void *p = 0; return *p; }
