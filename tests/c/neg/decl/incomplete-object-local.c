// FEATURES: lang.diag.incomplete-type
// MODE: compile-fail
// 6.7p7 - an object with no linkage shall have a complete type
int main(void) { struct S s; return 0; }
