// FEATURES: lang.type.compat
// MODE: compile-fail
// 6.2.7p1 + 6.5.2.2p2 - structs with the same members in a different order
// are not compatible; the argument type shall be compatible with the
// parameter type
struct A { int a; int b; };
struct B { int b; int a; };
int sum(struct B s) { return s.a + s.b; }
int main(void) { struct A x = {1, 2}; return sum(x); }
