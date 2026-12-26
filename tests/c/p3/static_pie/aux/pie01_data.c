// Auxiliary object for pie01: data and code the main object points at.
int pie01_val = 5;
static int pie01_hidden = 11;
int *pie01_ptr = &pie01_hidden;    /* relocated pointer defined in another object */
int pie01_twice(int x) { return 2 * x + *pie01_ptr - 11; }
