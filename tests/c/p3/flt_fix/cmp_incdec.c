// FEATURES: lang.decl.complex-declarator lang.expr.incdec lang.expr.member lang.type.float-arith
/* ++/-- on complex lvalues: only the real part changes by +-1; the value of
   the expression is the whole old/new complex object (GNU extension). */
volatile double _Complex zd = 1.0 + 2.0i;
volatile float _Complex zf = 3.0f + 4.0if;
volatile long double _Complex zl = 5.0L + 6.0iL;
int main(void) {
    double _Complex od;
    od = zd++;                       /* value = old object */
    if (__real__ od != 1.0 || __imag__ od != 2.0) return 1;
    if (__real__ zd != 2.0 || __imag__ zd != 2.0) return 2;
    od = zd--;
    if (__real__ od != 2.0 || __imag__ od != 2.0) return 3;
    if (__real__ zd != 1.0 || __imag__ zd != 2.0) return 4;
    float _Complex of;
    of = zf++;
    if (__real__ of != 3.0f || __imag__ of != 4.0f) return 5;
    if (__real__ zf != 4.0f || __imag__ zf != 4.0f) return 6;
    long double _Complex ol;
    ol = zl--;
    if (__real__ ol != 5.0L || __imag__ ol != 6.0L) return 7;
    if (__real__ zl != 4.0L || __imag__ zl != 6.0L) return 8;
    return 0;
}
