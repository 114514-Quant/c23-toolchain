// FEATURES: lang.diag.incomplete-type
// MODE: compile-fail
// 6.9.1p5 - a parameter of a function definition shall have a complete type
void f(struct S s) { }
