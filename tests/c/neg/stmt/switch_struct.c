// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// switch on a struct condition
struct S { int f; };
int main(void) { struct S s; switch (s) { case 1: break; } return 0; }
