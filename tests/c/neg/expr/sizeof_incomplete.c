// FEATURES: lang.diag.incomplete-type
// MODE: compile-fail
// sizeof applied to an incomplete type
int main(void) { return (int)sizeof(struct S); }
