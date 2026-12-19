// FEATURES: pp.elifdef
// MODE: compile-fail
// C23 6.10.1p6: no #elifdef may follow the #else of the same chain
#if 1
#else
#elifdef W5_X
#endif
int main(void){return 0;}
