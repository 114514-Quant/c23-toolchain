// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// member not in struct (through pointer)
struct S { int f; };
int main(void) { struct S s, *p = &s; return p->g; }
