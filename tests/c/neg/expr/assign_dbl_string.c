// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
// string literal assigned to a floating object
int main(void) { double d; d = "abc"; return 0; }
