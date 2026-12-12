/* 32-bit integer division helpers called by g21k-generated code.
   Build one function per object with -DL_<name>.

   The SHARC has no integer divide. A shift-and-subtract loop of 32 steps
   took about 415 instructions a division [21478 simulator]: a DMR
   demodulator's burst (its symbol times and levels, a division each)
   took about 4 ms on the IC-705's DSP. The float divide is a reciprocal seed and Newton
   steps, about 19 instructions, so: the quotient estimated in float, then
   corrected with the remainder until 0 <= r < d, exact whatever the
   float's rounding (it is within a few units). About 45 instructions.
   Dividends from 2^31 (unsigned only, or INT_MIN) and a zero divisor keep
   the loop: rare, and the loop's results for d = 0 stay as they were. */

#if defined(L_udivsi3) || defined(L_umodsi3) || defined(L_divsi3) || defined(L_modsi3)
static unsigned udivmod_loop(unsigned n, unsigned d, unsigned *rem)
{
  unsigned q = 0, r = 0;
  int i;

  for (i = 31; i >= 0; i--) {
    r = (r << 1) | ((n >> i) & 1);
    if (r >= d) {
      r -= d;
      q |= 1u << i;
    }
  }
  *rem = r;
  return q;
}

static unsigned udivmod(unsigned n, unsigned d, unsigned *rem)
{
  unsigned q;
  int r;

  if (n < d) {
    *rem = n;
    return 0;
  }
  if (d <= 1 || n >= 0x80000000u) {
    if (d == 1) {
      *rem = 0;
      return n;
    }
    return udivmod_loop(n, d, rem);
  }
  /* 2 <= d <= n < 2^31: the quotient under 2^30, its estimate too */
  q = (unsigned)(int)((float)(int)n / (float)(int)d);
  /* n - q d is small (|q - n / d| is a few units): mod 2^32, as an int */
  r = (int)(n - q * d);
  while (r < 0) {
    q--;
    r += (int)d;
  }
  while ((unsigned)r >= d) {
    q++;
    r -= (int)d;
  }
  *rem = (unsigned)r;
  return q;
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
int __divsi3(int a, int b)
{
  unsigned r, q;
  int neg = (a < 0) != (b < 0);

  q = udivmod(a < 0 ? -(unsigned)a : a, b < 0 ? -(unsigned)b : b, &r);
  return neg ? -(int)q : (int)q;
}
#endif

#ifdef L_modsi3
int __modsi3(int a, int b)
{
  unsigned r;

  udivmod(a < 0 ? -(unsigned)a : a, b < 0 ? -(unsigned)b : b, &r);
  /* The remainder takes the sign of the dividend. */
  return a < 0 ? -(int)r : (int)r;
}
#endif
