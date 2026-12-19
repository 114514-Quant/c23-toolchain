// FEATURES: lang.decl.constexpr
// MODE: compile-fail
// ORACLE: none
constexpr int f(void){return 1;}
int main(void){return f();}
