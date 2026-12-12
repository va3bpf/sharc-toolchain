/* A register that holds a float constant is not holding an int one.

   After "r4 = 0.5f", reload's find_equiv_reg took r4 as already holding
   the int 0, because the low word of 0.5 as a host double is 0.  So jump2
   deleted the "r4 = 0" that the false path of an || chain needs, and the
   chain's value was whatever r4 held (from sharc-toolchain's first user, an
   SSB demodulator whose LSB came out as USB). */
#include "out.h"

struct setup { int mode; float lo, hi, bfo; };

static int upper;
static float fa, fb, bw, pwr;

static void design(float w) { bw = w; }
static void set_nco(float f) { fb = f; }

static void reset(const struct setup *s)
{
  float a = 0.5f * (s->lo + s->hi);
  float b;

  upper = s->mode == 0 || s->mode == 2 || s->mode == 5;
  b = upper ? a - s->bfo : s->bfo - a;
  design(0.5f * (s->hi - s->lo));
  set_nco(-b);
  fa = a;
  pwr = 0.0f;
}

int main(void)
{
  static const struct setup t[] = {
    { 0, 300, 2700, 1500 }, { 1, 300, 2700, 1500 }, { 2, 300, 700, 600 },
    { 3, 300, 700, 600 }, { 4, 100, 400, 2125 }, { 5, 100, 400, 2125 },
  };
  int i;

  for (i = 0; i < 6; i++) {
    reset(&t[i]);
    out_i("upper", upper);
    out_i("fb", (int)fb);
    out_i("fa", (int)fa);
    out_i("bw", (int)bw);
  }
  return 0;
}
