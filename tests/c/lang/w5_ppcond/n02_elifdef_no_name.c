// FEATURES: pp.elifdef
// MODE: compile-fail
// C23 6.10.1p3: elifdef requires an identifier as its argument
#ifdef W5_X
#elifdef
#endif
int main(void){return 0;}
