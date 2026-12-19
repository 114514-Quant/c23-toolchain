// FEATURES: pp.if-arith
// MODE: compile-fail
// ORACLE: any
#if 1 / 0
#endif
int main(void){return 0;}
