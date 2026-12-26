// FEATURES: libc.stdio.stdin libc.stdio.fgets
// STDIN: stdin_data.txt
#include <stdio.h>
#include <string.h>
int main(void) {
  char buf[32];
  if (fgets(buf, sizeof buf, stdin) != buf) return 1;
  if (strcmp(buf, "hello\n") != 0) return 2;
  if (fgets(buf, sizeof buf, stdin) != buf) return 3;
  if (strcmp(buf, "world\n") != 0) return 4;
  if (fgets(buf, sizeof buf, stdin) != NULL) return 5;
  if (!feof(stdin)) return 6;
  return 0;
}
