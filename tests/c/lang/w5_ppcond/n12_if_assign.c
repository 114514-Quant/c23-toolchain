// FEATURES: pp.if
// MODE: compile-fail
// C23 6.10.1p4: no assignment in the controlling expression
#if (1 = 2)
#endif
int main(void){return 0;}
