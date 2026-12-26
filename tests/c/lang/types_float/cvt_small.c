// FEATURES: lang.type.float-conv
// MODE: run
// real floating -> small integer types
#include <stdio.h>

int main(void) {
  printf("%d\n", (char)65.9f);
  printf("%d\n", (char)-65.9f);
  printf("%d\n", (char)127.9f);
  printf("%d\n", (signed char)-128.5f);
  printf("%d\n", (short)32767.9f);
  printf("%d\n", (short)-32768.9f);
  printf("%d\n", (unsigned char)255.9f);
  printf("%d\n", (unsigned short)65535.9f);
  printf("%d\n", 'A' + 0.9f < 66.0f);
  return 0;
}
