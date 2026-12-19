// FEATURES: pp.include-macro
// MODE: compile-fail
// ORACLE: any
#define H <no_such_header_xyz.h>
#include H
int main(void){return 0;}
