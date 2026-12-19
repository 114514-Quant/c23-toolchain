// FEATURES: lang.decl.enum
// ORACLE: gcc
// An enumerator with a negative value forces a signed underlying type.
enum E { N = -1, Z = 0 };
int main(void) {
  enum E x = N;
  int neg = (x - 1) < 0; /* signed: -2 < 0 */
  return neg == 1 ? 0 : 1;
}
