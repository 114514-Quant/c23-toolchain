// FEATURES: lang.decl.enum lang.diag.incomplete-type
// MODE: compile-fail
// ORACLE: any
enum E *p; /* enum E has no fixed underlying type and is never completed */
int main(void) { return (int)sizeof(*p); } /* 6.7.2.3: sizeof of an incomplete type */
