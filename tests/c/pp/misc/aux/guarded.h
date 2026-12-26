#ifndef MISC_GUARDED_H
#define MISC_GUARDED_H
#define GUARDED_BODY 1
#else
/* the guard works: second inclusion skips the body and lands here */
#define GUARDED_SKIPPED 1
#endif
