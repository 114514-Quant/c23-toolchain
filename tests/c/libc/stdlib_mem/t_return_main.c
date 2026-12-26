// FEATURES: libc.stdlib.exit
// MODE: run
// EXIT: 7
// ORACLE: any
/* Returning n from main is equivalent to exit(n). */
int main(void)
{
    return 7;
}
