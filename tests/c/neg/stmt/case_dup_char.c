// FEATURES: lang.diag.case-dup
// MODE: compile-fail
// duplicate case values via character constant and its value
int main(void) { int x = 1; switch (x) { case 'a': break; case 97: break; } return 0; }
