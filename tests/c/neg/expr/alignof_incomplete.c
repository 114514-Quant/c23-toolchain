// FEATURES: lang.diag.incomplete-type
// MODE: compile-fail
// _Alignof applied to an incomplete type
int main(void) { return _Alignof(struct S); }
