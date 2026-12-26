// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
// int value assigned to a struct object
struct S { int f; };
int main(void) { struct S s; s = 1; return 0; }
