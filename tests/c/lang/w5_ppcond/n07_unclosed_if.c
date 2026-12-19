// FEATURES: pp.nesting
// MODE: compile-fail
// C23 6.10.1: every #if group must be closed by a #endif
#if 1
int main(void){return 0;}
