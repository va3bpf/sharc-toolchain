/* 32-bit integer division helpers called by g21k-generated code.
   Build one function per object with -DL_<name>.  These are plain
   shift-and-subtract loops; a RECIPS-based assembly version would be faster. */

#if defined(L_udivsi3) || defined(L_umodsi3) || defined(L_divsi3) || defined(L_modsi3)
static unsigned udivmod(unsigned n, unsigned d, unsigned *rem)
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
