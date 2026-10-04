/* float -> unsigned long long.  libgcc2's version goes through 64-bit
   double, which would pull in software double routines; on SHARC a float
   splits exactly into two 32-bit halves with single-precision arithmetic. */

typedef unsigned long long UDItype;

union words {
  UDItype ll;
  struct { unsigned high, low; } s;   /* words are big-endian on the 21k */
};

UDItype __fixunssfdi(float a)
{
  union words w;

  if (!(a > 0.0f))
    return 0;
  w.s.high = (unsigned)(a / 4294967296.0f);
  w.s.low = (unsigned)(a - (float)w.s.high * 4294967296.0f);
  return w.ll;
}
