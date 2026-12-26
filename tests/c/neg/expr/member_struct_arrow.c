// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// member access with -> on a struct
struct S { int f; };
int main(void) { struct S s; return s->f; }
