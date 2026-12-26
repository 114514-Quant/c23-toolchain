// FEATURES: lang.diag.lvalue
// MODE: compile-fail
// assignment through a pointer to array yields an array, not assignable
int main(void) { int a[3]; int (*p)[3] = &a; *p = 0; return 0; }
