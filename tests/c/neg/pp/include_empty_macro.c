// FEATURES: pp.include-macro
// MODE: compile-fail
// ORACLE: any
#define H
#include H
int main(void){return 0;}
