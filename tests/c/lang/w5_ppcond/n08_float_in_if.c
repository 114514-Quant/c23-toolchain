// FEATURES: pp.if
// MODE: compile-fail
// C23 6.10.1p4: the controlling expression shall be an integer constant expression
#if 1.5
#endif
int main(void){return 0;}
