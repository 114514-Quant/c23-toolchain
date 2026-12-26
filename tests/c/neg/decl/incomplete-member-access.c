// FEATURES: lang.diag.incomplete-type
// MODE: compile-fail
// 6.5.3 - member access requires a completed type
struct S;
void f(struct S *p) { p->a; }
