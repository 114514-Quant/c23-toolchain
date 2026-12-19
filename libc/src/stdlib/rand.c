/*
 * rand.c — C23 pseudo-random sequence generation (7.22.2): rand, srand.
 *
 * The sequence is the C standard's example generator (footnote to 7.22.2.1),
 * which this libc pins as its exact rand() contract (see the locked test
 * tests/c/libc/stdlib_mem/t_rand_lcg.c):
 *
 *     state = state * 6364136223846793005 + 1442695040888963407   (mod 2^64)
 *     rand() = (int)((state >> 32) & RAND_MAX)          RAND_MAX = 2^31 - 1
 *     srand(seed) sets state = seed
 *
 * The multiply-add wraps mod 2^64, which unsigned arithmetic in C does by
 * definition.  C23 only, no builtins beyond docs/DESIGN.md §3.
 *
 * Thread safety (PH2-LIBC-REENTRANT): rand()/srand() share one sequence
 * state, so both take a static pthread mutex.  The sequence itself is
 * unchanged (the locked test above still passes); concurrent callers just
 * interleave in an unspecified order, as the standard allows.  Callers that
 * need independent per-thread sequences use rand_r() (POSIX,
 * libc/src/posix/stdlib/rand_posix.c), which keeps its state in the
 * caller's seed object and shares nothing.
 */
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>

static uint64_t state = 1; /* C23 7.22.2.1: as if srand(1) at program start */

/* All-zero = unlocked PTHREAD_MUTEX_NORMAL. */
static pthread_mutex_t rand_lock = PTHREAD_MUTEX_INITIALIZER;

void srand(unsigned int seed)
{
    pthread_mutex_lock(&rand_lock);
    state = seed;
    pthread_mutex_unlock(&rand_lock);
}

int rand(void)
{
    pthread_mutex_lock(&rand_lock);
    state = state * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
    unsigned int r = (unsigned int)((state >> 32) & UINT64_C(0x7fffffff));
    pthread_mutex_unlock(&rand_lock);
    return (int)r;
}
