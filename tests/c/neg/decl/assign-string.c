// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
// 6.5.17.2 - an array is not a modifiable lvalue
int main(void) { char s[4]; s = "abc"; return 0; }
