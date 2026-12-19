// FEATURES: lang.type.compat
// MODE: run
// FILES: aux/arr5.c
/* array declared with unknown size here, defined with a complete type in aux */
extern int arr[];
int main(void) { return (arr[0] == 1 && arr[4] == 5) ? 0 : 1; }
