// FEATURES: pp.ifdef
// MODE: compile-fail
// C23 6.10.1p2: ifdef requires an identifier as its argument
#ifdef
#endif
int main(void){return 0;}
