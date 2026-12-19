// FEATURES: lang.diag.goto-label
// MODE: compile-fail
// 6.8.7.2 - goto shall name a label in the enclosing function
int main(void) { goto nowhere; return 0; }
