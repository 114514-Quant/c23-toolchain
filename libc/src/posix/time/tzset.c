#define _DEFAULT_SOURCE 1
/* tzset.c — <bits/posix_time.h>: tzset().
 * lean-c23 (task PH2-POSIX-TIME).
 *
 * The library has a single UTC time scale (docs/DESIGN.md): there is no
 * timezone database and no daylight saving time, so tzset() has nothing to
 * configure.  It exists for source compatibility with programs that call it
 * before localtime_r()/strftime().
 */
#include <time.h>

void tzset(void)
{
}
