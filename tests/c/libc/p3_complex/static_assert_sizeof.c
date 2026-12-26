// FEATURES: lang.decl.static-assert lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
static_assert(sizeof(float _Complex) == 2 * sizeof(float), "fc size");
static_assert(sizeof(double _Complex) == 2 * sizeof(double), "dc size");
int main(void) { return 0; }
