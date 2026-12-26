// FEATURES: lang.decl.enum lang.decl.struct lang.decl.array-declarator lang.expr.member
// MODE: run
// ORACLE: any
// Enums as struct members and array elements; enum values compare and
// assign like integers.
#include <stdio.h>

enum Axis { AX = 1, AY = 2, AZ = 3 };

struct Point {
  enum Axis x;
  enum Axis y;
};

int main(void) {
  struct Point p;
  p.x = AX;
  p.y = AY;
  printf("%d %d\n", p.x, p.y);
  p.y = p.x + 1;             // int arithmetic, stored back as enum
  printf("%d %d\n", p.x, p.y);
  enum Axis arr[3] = {AX, AY, AZ};
  printf("%d %d %d\n", arr[0], arr[1], arr[2]);
  printf("%d\n", arr[0] + arr[1] + arr[2]);  // 6
  printf("%d %d\n", arr[0] < arr[1], arr[2] == AZ);
  return 0;
}
