// FEATURES: lang.type.enum-fixed lang.type.enum-underlying
// ORACLE: any
enum Small : unsigned char { A = 1, B = 200 };
enum Big : int { C = 70000 };
int main(void) {
  enum Small s = B;
  enum Big b = C;
  return (s == 200 && b == 70000) ? 0 : 1;
}
