// FEATURES: pp.predef-file-line
// ORACLE: any
#include <stdio.h>
#include <string.h>
int main(void) {
  /* __FILE__ names this translation unit as given to the compiler */
  if (strstr(__FILE__, "predef_file.c") == NULL) { puts("bad name"); return 1; }
  size_t n = strlen(__FILE__);
  if (n < 3 || strcmp(__FILE__ + n - 2, ".c") != 0) { puts("bad suffix"); return 2; }
  puts("file ok");
  return 0;
}
