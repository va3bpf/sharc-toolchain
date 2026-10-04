/* Included before each gcc.c-torture test (torture-one.sh). */
#define __attribute__(x)                /* GCC 2.3.3 mostly cannot parse it */
#define __builtin_prefetch(x...) ((void)0)
