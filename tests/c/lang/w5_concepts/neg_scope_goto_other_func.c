// FEATURES: lang.diag.goto-label
// MODE: compile-fail
// 6.2.1p7 - a label has function scope; it cannot be reached from another
// function
void f(void) { goto lab; }
void g(void) { lab: return; }
