// FEATURES: lang.diag.qualifier
// MODE: compile-fail
// 6.7.4 - a const object shall not be modified
int main(void) { const int c = 1; c = 2; return 0; }
