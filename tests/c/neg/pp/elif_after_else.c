// FEATURES: pp.elif
// MODE: compile-fail
// ORACLE: any
#if 1
#else
#elif 1
#endif
int main(void){return 0;}
