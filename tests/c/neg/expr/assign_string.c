// FEATURES: lang.diag.lvalue
// MODE: compile-fail
// a string literal is an array, not a modifiable lvalue
int main(void) { "abc" = "x"; return 0; }
