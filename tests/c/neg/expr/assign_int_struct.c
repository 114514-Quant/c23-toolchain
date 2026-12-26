// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
// struct value assigned to an int object
struct S { int f; };
int main(void) { struct S s; int x; x = s; return 0; }
