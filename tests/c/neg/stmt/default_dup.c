// FEATURES: lang.diag.case-dup
// MODE: compile-fail
// two default labels in one switch
int main(void) { int x = 1; switch (x) { default: break; default: break; } return 0; }
