// FEATURES: lang.diag.qualifier
// MODE: compile-fail
// write to a const-qualified struct member
struct S { const int f; };
int main(void) { struct S s = {1}; s.f = 2; return 0; }
