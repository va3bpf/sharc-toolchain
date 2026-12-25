/* SPDX-License-Identifier: MIT
   Copyright (c) 2026 The Open705 authors

   The helpers g21k calls for / and % on 32-bit integers: __udivsi3,
   __umodsi3, __divsi3 and __modsi3. build.sh compiles this file once for
   each, with -DL_<name>, so that each object holds one of them.

   The SHARC divides floats (a reciprocal seed and Newton steps) but has
   no integer divide; a 32-step bit-by-bit loop costs about 415
   instructions [21478 simulator]. So the quotient is estimated in float
   and the remainder then makes it exact:

   - n < 2^31: q = n / d in float. Floats carry 24 bits, so q is off by
     up to about q * 2^-22, a few units for q under 2^20 and up to a few
     hundred near 2^30. Its remainder n - q d is then small enough for an
     int; for a large q a second float step, r / d, takes most of the
     error out. Whatever is left (a unit or two) is stepped off until
     0 <= r < d.
   - n >= 2^31 (unsigned only, or INT_MIN's magnitude): twice the quotient
     of n / 2, which is at most 2 under the true one.
   - d = 0: quotient 0xFFFFFFFF and remainder n, what the bit-by-bit loop
     this replaces gave, so that no program sees a change. */

#if defined(L_udivsi3) || defined(L_umodsi3) || defined(L_divsi3) || defined(L_modsi3)

/* 1 <= d and n < 2^31 */
static unsigned div_below_2_31(unsigned n, unsigned d, unsigned *rem)
{
  unsigned q;
  int r, fix;

  if (n < d) {
    *rem = n;
    return 0;
  }
  if (d == 1) {
    *rem = 0;
    return n;
  }
  /* 2 <= d <= n < 2^31: both fit an int, and so does n - q d below */
  q = (unsigned)(int)((float)(int)n / (float)(int)d);
  r = (int)(n - q * d);
  if (q >= (1u << 20)) {
    fix = (int)((float)r / (float)(int)d);
    q += (unsigned)fix;
    r -= fix * (int)d;
  }
  for (; r < 0; r += (int)d)
    q--;
  for (; r >= (int)d; r -= (int)d)
    q++;
  *rem = (unsigned)r;
  return q;
}

static unsigned udivmod(unsigned n, unsigned d, unsigned *rem)
{
  unsigned q, r;

  if (d == 0) {
    *rem = n;
    return 0xFFFFFFFFu;
  }
  if (n < 0x80000000u)
    return div_below_2_31(n, d, rem);
  /* 2 q' d <= n, so r starts at 0 or more, and below 3 d */
  q = div_below_2_31(n >> 1, d, &r) << 1;
  r = n - q * d;
  while (r >= d) {
    q++;
    r -= d;
  }
  *rem = r;
  return q;
}

/* the magnitude of a, as an unsigned (INT_MIN's too) */
static unsigned magnitude(int a)
{
  return a < 0 ? 0u - (unsigned)a : (unsigned)a;
}
#endif

#ifdef L_udivsi3
unsigned __udivsi3(unsigned a, unsigned b)
{
  unsigned r;

  return udivmod(a, b, &r);
}
#endif

#ifdef L_umodsi3
unsigned __umodsi3(unsigned a, unsigned b)
{
  unsigned r;

  udivmod(a, b, &r);
  return r;
}
#endif

#ifdef L_divsi3
/* C's: the quotient rounded toward zero */
int __divsi3(int a, int b)
{
  unsigned r, q = udivmod(magnitude(a), magnitude(b), &r);

  return (a < 0) == (b < 0) ? (int)q : -(int)q;
}
#endif

#ifdef L_modsi3
/* C's: the remainder has the dividend's sign */
int __modsi3(int a, int b)
{
  unsigned r;

  udivmod(magnitude(a), magnitude(b), &r);
  return a < 0 ? -(int)r : (int)r;
}
#endif
