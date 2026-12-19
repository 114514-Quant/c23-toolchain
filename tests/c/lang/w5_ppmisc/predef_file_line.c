// FEATURES: pp.predef-file-line
// ORACLE: any
// C23 6.10.10.1: __FILE__ is the presumed file name and __LINE__ the presumed
// line number of the current source line.
#include <stdio.h>
#include <string.h>
int main(void) {
  int a = __LINE__;
  int b = __LINE__;
  if (a != 8 || b != 9) { puts("line"); return 1; }
  if (strstr(__FILE__, "predef_file_line.c") == NULL) { puts("name"); return 2; }
  if (strlen(__FILE__) < 3 || strcmp(__FILE__ + strlen(__FILE__) - 2, ".c") != 0) {
    puts("suffix");
    return 3;
  }
  puts("ok");
  return 0;
}
