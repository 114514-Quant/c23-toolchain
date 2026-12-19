// FEATURES: lang.diag.incomplete-type
// MODE: compile-fail
// dereference of a pointer to an incomplete type
struct S;
int main(void) { struct S *p; return *p; }
