/* <stdint.h> for the SHARC.  There are no 8- or 16-bit types: the smallest
   addressable unit is a 32-bit word, so only the "least" and "fast" forms
   exist below 32 bits. */
#ifndef _STDINT_H
#define _STDINT_H

typedef int                int32_t;
typedef unsigned int       uint32_t;
typedef long long          int64_t;
typedef unsigned long long uint64_t;

typedef int                int_least8_t,  int_least16_t,  int_least32_t;
typedef unsigned int       uint_least8_t, uint_least16_t, uint_least32_t;
typedef long long          int_least64_t;
typedef unsigned long long uint_least64_t;
typedef int                int_fast8_t,  int_fast16_t,  int_fast32_t;
typedef unsigned int       uint_fast8_t, uint_fast16_t, uint_fast32_t;
typedef long long          int_fast64_t;
typedef unsigned long long uint_fast64_t;

typedef int                intptr_t;
typedef unsigned int       uintptr_t;
typedef long long          intmax_t;
typedef unsigned long long uintmax_t;

#define INT32_MIN  (-2147483647 - 1)
#define INT32_MAX  2147483647
#define UINT32_MAX 4294967295U
#define INT64_MIN  (-9223372036854775807LL - 1)
#define INT64_MAX  9223372036854775807LL
#define UINT64_MAX 18446744073709551615ULL
#define INTPTR_MIN INT32_MIN
#define INTPTR_MAX INT32_MAX
#define UINTPTR_MAX UINT32_MAX
#define SIZE_MAX   4294967295UL

#endif /* _STDINT_H */
