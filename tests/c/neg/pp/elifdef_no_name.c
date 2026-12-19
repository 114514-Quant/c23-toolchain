// FEATURES: pp.elifdef
// MODE: compile-fail
// ORACLE: any
#ifdef X
#elifdef
#endif
int main(void){return 0;}
