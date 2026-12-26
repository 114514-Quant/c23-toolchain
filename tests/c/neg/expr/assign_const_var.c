// FEATURES: lang.diag.qualifier
// MODE: compile-fail
// assignment to a const-qualified object
int main(void) { const int c = 1; c = 2; return 0; }
