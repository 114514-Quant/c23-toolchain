// FEATURES: pp.if
// MODE: compile-fail
// C23 6.10.1p4: a string literal is not valid in the controlling expression
#if "w5"
#endif
int main(void){return 0;}
