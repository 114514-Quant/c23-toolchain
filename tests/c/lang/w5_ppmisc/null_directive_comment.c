// FEATURES: pp.null-directive
// ORACLE: any
// C23 6.10.9p1: "#" followed by whitespace/comments is still the null directive.
#include <stdio.h>
# /* only a comment */
#
int main(void) {
  puts("ok");
  return 0;
}
