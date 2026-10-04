/* Linked into each gcc.c-torture test (torture-one.sh): built-ins that
   current GCC provides but GCC 2.3.3 does not know, so the tests call them
   as ordinary functions.  (GCC 2.3.3 already knows __builtin_memcpy,
   memcmp, strcmp, strcpy and strlen.) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void __builtin_abort(void) { abort(); }
void __builtin_exit(int status) { exit(status); }
void *__builtin_memset(void *d, int c, size_t n) { return memset(d, c, n); }

/* Output only matters on failure paths; print the format string as is. */
int printf(const char *format, ...) { return fputs(format, stdout); }
int __builtin_printf(const char *format, ...) { return fputs(format, stdout); }
