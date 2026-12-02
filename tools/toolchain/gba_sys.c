/*
 * Minimal system glue so devkitPro's gba_crt0.s links against the
 * Arm GNU Toolchain's newlib (instead of devkitARM's libsysbase).
 *
 * gba_crt0 stores the end of EWRAM in fake_heap_end before main() runs.
 * _sbrk hands out heap memory from the end of the program's EWRAM data
 * up to that address. The game uses no other syscalls (no files, no
 * console), so none are provided: a change that needs one fails to link
 * with an undefined reference instead of linking a stub that fails at
 * run time.
 */
#include <errno.h>
#include <stddef.h>

char *fake_heap_end;
extern char __eheap_start[];

void *_sbrk(ptrdiff_t incr)
{
    static char *heap_end;
    char *prev;

    if (heap_end == NULL)
        heap_end = __eheap_start;
    if (heap_end + incr > fake_heap_end) {
        errno = ENOMEM;
        return (void *)-1;
    }
    prev = heap_end;
    heap_end += incr;
    return prev;
}
