// FEATURES: lang.type.compat
// MODE: compile
/* array of unknown size completed by a later declaration:
   the two declarations have compatible types */
extern int arr[];
int arr[3];
_Static_assert(sizeof(arr) == 12, "completed array");

/* int() declares int(void) in C23; compatible with the definition */
int f();
int f(void) { return 42; }

/* typedef redeclaration */
typedef int T;
typedef int T;
typedef signed int S;
S s = 5;
T t = 6;

int main(void) { return f() == 42 && s + t == 11 ? 0 : 1; }
