/* start.c — __libc_start_main: library initialization and the call into main.
 * lean-c23 W2-LIBC-START + PH2-PTHREAD-CORE (ELEC-517).
 *
 * Called from _start (libc/arch/x86_64/crt1.s) with the main function and the
 * process arguments. Initializes the library state (environ), sets up the
 * main thread's TLS block and thread control block (docs/PHASE2.md §TLS ABI:
 * PT_TLS is found through AT_PHDR/AT_PHENT/AT_PHNUM of the auxiliary vector,
 * which follows envp, with a fallback that re-reads the program headers from
 * the executable file itself for linkers whose program header table is not
 * covered by a PT_LOAD segment), runs the .init_array constructors, registers
 * the .fini_array runner with atexit and never returns: the value of main is
 * passed to exit() so atexit handlers run and streams are flushed.
 */
#include <string.h>
#include <stdlib.h>
#include "../internal/syscall.h"
#include "../internal/thread.h"
#include "../thread/core/pthread_impl.h"

char **environ;

/* ELF auxiliary vector and program header constants (x86-64 System V). */
#define AT_NULL 0
#define AT_PHDR  3
#define AT_PHENT 4
#define AT_PHNUM 5
#define PT_TLS   7

struct elf64_phdr {
	int p_type;
	int p_flags;
	unsigned long p_offset;
	unsigned long p_vaddr;
	unsigned long p_paddr;
	unsigned long p_filesz;
	unsigned long p_memsz;
	unsigned long p_align;
};

/* TLS segment description, consumed by pthread_create (pthread_create.c). */
extern unsigned long __c23_tls_memsz;
extern unsigned long __c23_tls_filesz;
extern unsigned long __c23_tls_align;
extern const void *__c23_tls_image;

/* Load base of the executable image (PIE-CORE). rcrt1.s stores it there
 * after self-relocating a static PIE; for a non-PIE ET_EXEC link nothing
 * writes it and it stays 0, which is the correct base. PT_TLS p_vaddr is
 * a link-time address, so the runtime address of the TLS initializer
 * image is p_vaddr + __c23_load_base. */
unsigned long __c23_load_base;

static struct tcb *main_tcb;

/* Fallback PT_TLS discovery. This toolchain's linker places the program
 * header table outside any PT_LOAD segment, so the kernel reports
 * AT_PHDR = 0 and the auxv scan finds nothing. Re-derive the same
 * information by reading the program headers out of the executable file
 * itself (/proc/self/exe) with raw syscalls — this runs before main, so
 * no stdio is available yet. For a statically linked non-PIE image the
 * PT_TLS p_vaddr is the runtime address of the TLS initializer image. */
static void find_tls_from_exe(void)
{
	struct elf64_ehdr {
		unsigned char e_ident[16];
		unsigned short e_type;
		unsigned short e_machine;
		unsigned int e_version;
		unsigned long e_entry;
		unsigned long e_phoff;
		unsigned long e_shoff;
		unsigned int e_flags;
		unsigned short e_ehsize;
		unsigned short e_phentsize;
		unsigned short e_phnum;
	} eh;
	static unsigned char buf[8 * sizeof(struct elf64_phdr)];

	long fd = __syscall3(SYS_open, (long)"/proc/self/exe", 0 /* O_RDONLY */, 0);
	if (fd < 0)
		return;
	if (__syscall4(SYS_pread64, fd, (long)&eh, sizeof(eh), 0) != (long)sizeof(eh) ||
	    eh.e_ident[0] != 0x7f || eh.e_ident[1] != 'E' || eh.e_ident[2] != 'L' ||
	    eh.e_ident[3] != 'F' || eh.e_ident[4] != 2 /* ELFCLASS64 */ ||
	    eh.e_phentsize != sizeof(struct elf64_phdr) || eh.e_phnum == 0 ||
	    eh.e_phnum > 4096 || eh.e_phoff == 0)
		goto out;

	for (unsigned long base = 0; base < eh.e_phnum; base += 8) {
		unsigned long n = eh.e_phnum - base;
		if (n > 8)
			n = 8;
		long r = __syscall4(SYS_pread64, fd, (long)buf, (long)(n * sizeof(struct elf64_phdr)),
		                    (long)(eh.e_phoff + base * sizeof(struct elf64_phdr)));
		if (r != (long)(n * sizeof(struct elf64_phdr)))
			break;
		for (unsigned long i = 0; i < n; i++) {
			const struct elf64_phdr *h =
				(const struct elf64_phdr *)(buf + i * sizeof(struct elf64_phdr));
			if (h->p_type == PT_TLS) {
				__c23_tls_image =
					(const void *)(h->p_vaddr + __c23_load_base);
				__c23_tls_filesz = h->p_filesz;
				__c23_tls_memsz = h->p_memsz;
				__c23_tls_align = h->p_align ? h->p_align : 1;
				goto out;
			}
		}
	}
out:
	__syscall1(SYS_close, fd);
}

static void call_array(void (*const *begin)(void), void (*const *end)(void))
{
	for (; begin < end; begin++)
		(*begin)();
}

void __c23_call_init_array(void)
{
	extern char __init_array_start[], __init_array_end[];
	call_array((void (*const *)(void))__init_array_start,
	           (void (*const *)(void))__init_array_end);
}

static void call_fini_array(void)
{
	extern char __fini_array_start[], __fini_array_end[];
	call_array((void (*const *)(void))__fini_array_start,
	           (void (*const *)(void))__fini_array_end);
}

_Noreturn void __libc_start_main(int (*main)(int, char **, char **), int argc,
                                 char **argv, char **envp)
{
	environ = envp;

	/* The auxiliary vector follows envp's NULL terminator. */
	char **e = envp;
	while (*e)
		e++;
	const unsigned long *auxv = (const unsigned long *)(e + 1);
	unsigned long phent = 0, phnum = 0, phdr = 0;
	for (const unsigned long *p = auxv; p[0] != AT_NULL; p += 2) {
		if (p[0] == AT_PHDR)
			phdr = p[1];
		else if (p[0] == AT_PHENT)
			phent = p[1];
		else if (p[0] == AT_PHNUM)
			phnum = p[1];
	}
	int found = 0;
	if (phdr && phent == sizeof(struct elf64_phdr)) {
		const unsigned char *ph = (const unsigned char *)phdr;
		for (unsigned long i = 0; i < phnum; i++, ph += phent) {
			const struct elf64_phdr *h = (const struct elf64_phdr *)ph;
			if (h->p_type == PT_TLS) {
				__c23_tls_image =
					(const void *)(h->p_vaddr + __c23_load_base);
				__c23_tls_filesz = h->p_filesz;
				__c23_tls_memsz = h->p_memsz;
				__c23_tls_align = h->p_align ? h->p_align : 1;
				found = 1;
			}
		}
	}
	if (!found)
		find_tls_from_exe();

	/* Main thread: one mapping holding the TLS block and the TCB (the
	 * stack comes from the kernel). The linker computes TLS offsets
	 * against tls_size = round_up(p_memsz, p_align) — the distance from
	 * the start of the TLS template to the TCB — so the initializer
	 * image must land at TP - tls_size, even when the block is padded
	 * further for the TCB's 16-byte alignment. */
	unsigned long align = __c23_tls_align > 16 ? __c23_tls_align : 16;
	size_t block = (__c23_tls_memsz + align - 1) / align * align;
	size_t tls_size = __c23_tls_align
	                          ? (__c23_tls_memsz + __c23_tls_align - 1) / __c23_tls_align * __c23_tls_align
	                          : __c23_tls_memsz;
	size_t size = block + PTHREAD_TCB_SIZE;
	long map = __syscall6(SYS_mmap, 0, (long)size, 3 /* RW */, 0x22 /* PRIVATE|ANON */,
	                      -1, 0);
	if (map < 0 && map > -4096L)
		for (;;)
			__syscall1(SYS_exit_group, 127);
	main_tcb = (struct tcb *)(map + (long)block);
	main_tcb->self = main_tcb;
	main_tcb->tid = 0;
	main_tcb->detached = 0;
	main_tcb->is_main = 1;
	if (__c23_tls_filesz)
		memcpy((char *)main_tcb - (long)tls_size, __c23_tls_image, __c23_tls_filesz);
	main_tcb->tid = (int)__syscall1(SYS_set_tid_address, (long)&main_tcb->tid);
	__set_thread_area(main_tcb);

	/* Register the .fini_array runner BEFORE the .init_array constructors
	 * run (glibc and musl do the same): an atexit handler registered from a
	 * constructor must run before the destructors.  Register it only when
	 * the array is non-empty: the atexit list is a fixed-size table (32
	 * slots) and must stay fully available to the program while the linker
	 * does not emit the bounds. */
	{
		extern char __fini_array_start[], __fini_array_end[];
		if (__fini_array_start != __fini_array_end)
			atexit(call_fini_array);
	}
	__c23_call_init_array();
	exit(main(argc, argv, envp));
}
