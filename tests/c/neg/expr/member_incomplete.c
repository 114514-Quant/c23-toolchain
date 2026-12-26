// FEATURES: lang.diag.incomplete-type
// MODE: compile-fail
// member access into an incomplete struct type
struct S;
int main(void) { struct S *p; return p->f; }
