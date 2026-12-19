/* rand_posix.c — BSD random-number interface: srandom(), random(),
 * rand_r().  lean-c23 phase 2 (ELEC-522).
 *
 * srandom()/random() implement the glibc TYPE_3 additive-feedback
 * generator so sequences match glibc exactly for a given seed:
 *   - state[0] = seed (0 replaced by 1); state[i] = (16807 *
 *     state[i-1]) mod 2147483647 (Schrage's method) for i = 1..30;
 *   - a ring of 31 words with the feedback pointer 3 slots ahead of the
 *     base pointer: each output does state[f] += state[r];
 *   - the first 310 outputs are discarded, as glibc does.
 * rand_r() follows glibc's reentrant generator: each call runs THREE
 * steps of the LCG x = x*1103515245 + 12345 (mod 2^32) and assembles
 * the 31-bit result from the three quotients x / 65536 — the first
 * taken mod 2048 (11 bits), the next two mod 1024 (10 bits each),
 * shifted left and xor-ed in call order.  The final LCG state is
 * written back to *seedp, so the sequence continues across calls.
 * (The single-step POSIX-sample variant — one LCG step, result bits
 * 16..30 — is NOT what glibc produces and is not used here.)
 */

#define _DEFAULT_SOURCE /* random()/srandom()/rand_r() via <stdlib.h> */

#include <stdlib.h>
#include <stdint.h>

long random(void); /* called by srandom() before its definition */

static uint32_t rnd_state[31];
static int rnd_f; /* feedback slot (glibc fptr) */
static int rnd_r; /* base slot (glibc rptr) */

void srandom(unsigned seed)
{
	if (seed == 0)
		seed = 1;
	rnd_state[0] = (uint32_t)seed;
	for (int i = 1; i < 31; i++) {
		/* Schrage: 16807 * state[i-1] mod 2147483647 */
		long hi = (long)rnd_state[i - 1] / 127773L;
		long lo = (long)rnd_state[i - 1] % 127773L;
		long word = 16807L * lo - 2836L * hi;
		if (word < 0)
			word += 2147483647L;
		rnd_state[i] = (uint32_t)word;
	}
	rnd_f = 3; /* glibc: fptr = &state[SEP_3] */
	rnd_r = 0; /* glibc: rptr = &state[0] */
	for (int k = 0; k < 10 * 31; k++) /* discard 310 outputs */
		random();
}

long random(void)
{
	rnd_state[rnd_f] += rnd_state[rnd_r];
	long v = (long)((uint32_t)rnd_state[rnd_f] >> 1) & 0x7fffffffL;
	rnd_f = (rnd_f + 1) % 31;
	rnd_r = (rnd_r + 1) % 31;
	return v;
}

int rand_r(unsigned *seedp)
{
	uint32_t next = *seedp;
	uint32_t r;

	next = next * 1103515245u + 12345u;
	r = (next / 65536u) % 2048u; /* bits 0..10 */

	next = next * 1103515245u + 12345u;
	r = (r << 10) ^ ((next / 65536u) % 1024u); /* bits 11..20 */

	next = next * 1103515245u + 12345u;
	r = (r << 10) ^ ((next / 65536u) % 1024u); /* bits 21..30 */

	*seedp = next;
	return (int)r;
}
