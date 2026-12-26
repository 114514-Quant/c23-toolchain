// FEATURES: lang.diag.qualifier
// MODE: compile-fail
// write through a pointer to const
int main(void) { int x = 0; const int *p = &x; *p = 1; return 0; }
