// FEATURES: pp.elif
// MODE: compile-fail
// C23 6.10.1p6: no #elif may follow the #else of the same chain
#if 1
#else
#elif 1
#endif
int main(void){return 0;}
