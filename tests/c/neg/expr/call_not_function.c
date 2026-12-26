// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// call of an object that is not a function
int main(void) { int x = 0; return x(); }
