// FEATURES: pp.if
// MODE: compile-fail
// C23 6.10.1p1: the pp-expression grammar has no comma operator
#if 1, 2
#endif
int main(void){return 0;}
