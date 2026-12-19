// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
// void function result assigned to an object
void f(void);
int main(void) { int x; x = f(); return 0; }
