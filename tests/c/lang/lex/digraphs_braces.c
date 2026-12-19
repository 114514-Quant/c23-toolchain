// FEATURES: lang.lex.digraphs
// ORACLE: any
#include <stdio.h>
int main(void) {
  <% int y = 2; y = y * 3; printf("%d\n", y); %>
  <%
    int z = 4;
    printf("%d\n", z);
  %>
  return 0;
}
