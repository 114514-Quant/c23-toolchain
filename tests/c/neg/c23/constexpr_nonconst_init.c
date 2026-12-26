// FEATURES: lang.decl.constexpr
// MODE: compile-fail
// ORACLE: none
int n = 5;
constexpr int m = n;
int main(void){return m;}
