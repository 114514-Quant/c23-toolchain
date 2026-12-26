// FEATURES: pp.error
// MODE: compile-fail
// ORACLE: any
// C23 6.10.7p1: an #error in the taken #else branch of a conditional is active.
#if 0
int not_taken = 1;
#else
#error taken branch must fail
#endif
int main(void) { return 0; }
