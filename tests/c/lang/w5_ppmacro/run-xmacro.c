// FEATURES: pp.paste pp.stringize
// MODE: run
// EXIT: 0
// X-macro: one list drives both an enum and a string table.
#include <stdio.h>
#include <string.h>
#define LIST X(apple) X(banana) X(cherry)
#define X(n) n,
enum fruit { LIST X(end) };
#undef X
#define X(n) #n,
static const char *const names[] = { LIST };
#undef X
int main(void) {
  printf("%d %s %s %s\n", (int)cherry, names[0], names[1], names[2]);
  return (strcmp(names[0], "apple") == 0 && strcmp(names[2], "cherry") == 0) ? 0 : 1;
}
