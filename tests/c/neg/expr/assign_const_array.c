// FEATURES: lang.diag.qualifier
// MODE: compile-fail
// write to an element of a const-qualified array
int main(void) { const int a[3] = {1, 2, 3}; a[1] = 9; return 0; }
