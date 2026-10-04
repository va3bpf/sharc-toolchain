/* <limits.h> for the SHARC: every integer type except long long is 32 bits. */
#ifndef _LIMITS_H
#define _LIMITS_H

#define CHAR_BIT   32
#define SCHAR_MIN  (-2147483647 - 1)
#define SCHAR_MAX  2147483647
#define UCHAR_MAX  4294967295U
#define CHAR_MIN   SCHAR_MIN
#define CHAR_MAX   SCHAR_MAX
#define SHRT_MIN   SCHAR_MIN
#define SHRT_MAX   SCHAR_MAX
#define USHRT_MAX  UCHAR_MAX
#define INT_MIN    SCHAR_MIN
#define INT_MAX    SCHAR_MAX
#define UINT_MAX   UCHAR_MAX
#define LONG_MIN   (-2147483647L - 1)
#define LONG_MAX   2147483647L
#define ULONG_MAX  4294967295UL
#define LLONG_MIN  (-9223372036854775807LL - 1)
#define LLONG_MAX  9223372036854775807LL
#define ULLONG_MAX 18446744073709551615ULL
#define MB_LEN_MAX 1

#endif /* _LIMITS_H */
