// FEATURES: pp.func-macro pp.empty-args
// MODE: compile-fail
// ORACLE: any
#define ADD(a, b) ((a) + (b))
int main(void){ return ADD(1); }
