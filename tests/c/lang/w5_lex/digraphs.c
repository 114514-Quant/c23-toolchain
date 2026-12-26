// FEATURES: lang.lex.digraphs
// ORACLE: host
%:include <stdio.h>
%:define ADD3(a, b, c) ((a) + (b) + (c))
%:define CAT(a, b) a %:%: b
int main(void) <%
  int arr<:3:> = <% 10, 20, 30 %>;
  printf("%d\n", arr<:0:>);
  printf("%d\n", arr<:2:>);
  printf("%d\n", ADD3(1, 2, 3));
  printf("%d\n", CAT(1, 2));
  return 0;
%>
