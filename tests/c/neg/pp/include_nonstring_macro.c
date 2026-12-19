// FEATURES: pp.include-macro
// MODE: compile-fail
// ORACLE: any
#define H 1
#include H
int main(void){return 0;}
