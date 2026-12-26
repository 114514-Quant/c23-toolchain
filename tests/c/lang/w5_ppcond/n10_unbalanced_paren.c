// FEATURES: pp.if
// MODE: compile-fail
// C23 6.10.1p1: the controlling expression must be well-formed
#if (1 + 2
#endif
int main(void){return 0;}
