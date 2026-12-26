// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
// struct value initializing an int object
struct S { int f; };
int main(void) { struct S s; int x = s; return 0; }
