// FEATURES: pp.predef-std
// MODE: compile-fail
// ORACLE: none
// C23 6.10.10p3: none of the predefined macro names shall be the subject of a
// #define or #undef directive; __LINE__ is one of them. (clang 15 only warns;
// see predef_neg_define_file.c)
#define __LINE__ 5
int main(void) { return 0; }
