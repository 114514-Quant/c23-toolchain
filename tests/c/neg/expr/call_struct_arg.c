// FEATURES: lang.diag.call-args
// MODE: compile-fail
// struct passed where a scalar parameter is declared
struct S { int f; };
void g(int a);
int main(void) { struct S s; g(s); return 0; }
