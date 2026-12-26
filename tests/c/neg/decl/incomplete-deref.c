// FEATURES: lang.diag.incomplete-type
// MODE: compile-fail
// 6.5.3.2 - indirection through a pointer to an incomplete type
struct S;
void f(struct S *p) { *p; }
