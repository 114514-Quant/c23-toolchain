// FEATURES: lang.expr.member lang.type.float-arith
/* __real__/__imag__ on non-complex arithmetic operands (GNU extension):
   __real__ x is x itself; __imag__ x is 0 of the operand's type. */
volatile double d = 2.5;
volatile float f = 1.5f;
volatile int i = 7;
enum E { A, B };
volatile enum E e = B;
int main(void) {
    if (__real__ d != 2.5) return 1;
    if (__imag__ d != 0.0) return 2;
    if (__real__ f != 1.5f) return 3;
    if (__imag__ f != 0.0f) return 4;
    if (__imag__ i != 0) return 5;
    if (__real__ i != 7) return 6;
    if (__real__ e != B) return 7;
    if (__imag__ e != 0) return 8;
    return 0;
}
