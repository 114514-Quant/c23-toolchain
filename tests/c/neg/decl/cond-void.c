// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// 6.8.4.1 - the controlling expression of if shall have scalar type
void f(void);
void g(void) { if (f()) { } }
