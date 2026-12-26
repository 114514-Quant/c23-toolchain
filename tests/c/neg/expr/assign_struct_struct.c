// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
// assignment between distinct struct types
struct A { int f; };
struct B { int g; };
int main(void) { struct A a; struct B b; a = b; return 0; }
