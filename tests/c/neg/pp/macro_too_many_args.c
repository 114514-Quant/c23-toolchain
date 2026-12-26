// FEATURES: pp.func-macro
// MODE: compile-fail
// ORACLE: any
#define ADD(a, b) ((a) + (b))
int main(void){ return ADD(1, 2, 3); }
