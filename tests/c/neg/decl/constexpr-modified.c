// FEATURES: lang.diag.constexpr
// MODE: compile-fail
// ORACLE: none
// 6.7.2p5 - a constexpr object is const and shall not be modified
constexpr int k = 1;
int main(void) { k = 2; return 0; }
