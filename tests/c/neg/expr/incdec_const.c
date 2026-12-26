// FEATURES: lang.diag.qualifier
// MODE: compile-fail
// increment of a const-qualified object
int main(void) { const int c = 1; c++; return 0; }
