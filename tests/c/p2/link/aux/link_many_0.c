extern int sq_1(int), sq_2(int), sq_3(int), sq_4(int), sq_5(int);
int (*const fns[5])(int) = {sq_1, sq_2, sq_3, sq_4, sq_5};
const int weights[5] = {2, 8, 18, 32, 50};
