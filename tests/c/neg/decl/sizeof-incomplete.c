// FEATURES: lang.diag.incomplete-type
// MODE: compile-fail
// 6.5.4.5 - sizeof shall not be applied to an incomplete type
struct S;
int main(void) { return (int)sizeof(struct S); }
