/* malloc_posix.c — POSIX allocation extensions: posix_memalign() and
 * reallocarray().  lean-c23 phase 2 (ELEC-522).
 *
 * posix_memalign() validates the alignment (power of two, multiple of
 * sizeof(void *)) and delegates to the ISO aligned_alloc(); unlike
 * aligned_alloc it reports failures through the return value instead of
 * errno.  reallocarray() is realloc() with an overflow-checked product.
 */

#define _DEFAULT_SOURCE /* posix_memalign()/reallocarray() via <stdlib.h> */

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

int posix_memalign(void **memptr, size_t alignment, size_t size)
{
	if (memptr == NULL)
		return EINVAL;
	if (alignment < sizeof(void *) ||
	    (alignment & (alignment - 1)) != 0)
		return EINVAL;

	/* size 0 still yields a unique pointer (freeable), like glibc */
	void *p = aligned_alloc(alignment, size != 0 ? size : 1);
	if (p == NULL)
		return ENOMEM;
	*memptr = p;
	return 0;
}

void *reallocarray(void *ptr, size_t nmemb, size_t size)
{
	if (nmemb != 0 && size != 0 && nmemb > SIZE_MAX / size) {
		errno = ENOMEM;
		return NULL;
	}
	return realloc(ptr, nmemb * size);
}
