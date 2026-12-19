// FEATURES: lang.init.static-address lang.decl.pointer-declarator
// ORACLE: any
#include <stdio.h>
static char s[] = "hello";
static char *sp = s + 1;
static char *sp2 = &s[3];
static int arr[3] = {7, 8, 9};
static int (*pa)[3] = &arr;
int main(void) {
  printf("%s %s\n", sp, sp2);
  printf("%d\n", (*pa)[1]);
  return 0;
}
