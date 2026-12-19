// FEATURES: pp.predef-std
// MODE: compile-fail
// ORACLE: any
// C23 6.10.10p3: the identifier "defined" shall not be the subject of a
// #define or #undef directive.
#define defined 1
int main(void) { return 0; }
