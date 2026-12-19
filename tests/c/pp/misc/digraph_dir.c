// FEATURES: pp.digraph-hash
// ORACLE: any
%:include <stdio.h>
%:define DIG_VAL 9
int main(void) {
  %:if DIG_VAL == 9
  puts("digraph ok");
  %:endif
  return 0;
}
