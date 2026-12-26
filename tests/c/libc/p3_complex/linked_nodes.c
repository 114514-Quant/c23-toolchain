// FEATURES: lang.decl.struct lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
struct node { double _Complex z; struct node *next; };
int main(void) {
  struct node n1 = { CMPLX(1.0, 1.0), 0 }, n2 = { CMPLX(2.0, 2.0), 0 };
  n1.next = &n2; n2.next = &n1;
  double _Complex s = n1.next->z + n2.next->z;
  printf("%.1f %.1f\n", creal(s), cimag(s));
  return 0;
}
