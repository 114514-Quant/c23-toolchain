// FEATURES: lang.diag.case-dup
// MODE: compile-fail
// duplicate case values via enum constant
enum E { A = 1 };
int main(void) { int x = 1; switch (x) { case A: break; case 1: break; } return 0; }
