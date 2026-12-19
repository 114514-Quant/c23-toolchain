// FEATURES: libc.ctype.isalnum libc.ctype.isdigit libc.ctype.tolower
// MODE: compile
#include <ctype.h>

int (*const classes[])(int) = {
  isalnum, isalpha, isblank, iscntrl, isdigit,
  isgraph, islower, isprint, ispunct, isspace, isupper, isxdigit
};
int (*const maps[])(int) = { tolower, toupper };

int main(void) {
  return (classes[0] == 0 || maps[0] == 0);
}
