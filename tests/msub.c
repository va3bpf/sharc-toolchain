/* A multiply-subtract whose minuend has to be reloaded into MRF.

   "46 - 2 * k" became one SHARC multiply-subtract, "r2 = mrf - r9 * r3",
   which takes its minuend from MRF. The 46 lived in m0, and reaching MRF
   from there takes two steps (m0 -> r15 -> r12 -> MRF: a tertiary
   reload). reload1.c emitted the first two and lost the last, so the
   instruction read MRF without the 46. Found in DMR's sync patterns
   (OpenDMR dmr_demod.c make_patterns): -3 1 1 1 ... instead of
   +3 -3 +3 +3 ..., and no sync ever found. */
#include "out.h"

typedef int int8_t;
typedef unsigned uint8_t;
typedef unsigned long long uint64_t;

static const uint64_t words[9] = { 0, 0x755FD7DF75F7ull, 0x8AA028208A08ull,
  0x7F7D5DD57DFDull, 0x808A22A2820Aull, 0xF7FDD5DDFD55ull, 0x08022A2202AAull,
  0xD7557F5FF7F5ull, 0x28AA80A0080Aull };
static const uint8_t kinds[4] = { 1U, 3U, 5U, 7U };
static int8_t patterns[4][24], data_patterns[4][24];
static uint64_t mask[3], positive[4][3];

static int8_t level_of(unsigned d)
{
  static const int8_t lv[4] = { 1, 3, -1, -3 };
  return lv[d & 3U];
}

static void make(void)
{
  int p, k, ph;

  for (p = 0; p < 4; p++) {
    uint64_t w = words[kinds[p]];
    for (k = 0; k < 24; k++) {
      patterns[p][k] = level_of((unsigned)(w >> (46 - 2 * k)));
      data_patterns[p][k] = (int8_t)-patterns[p][k];
    }
  }
  for (ph = 0; ph < 3; ph++)
    for (k = 0; k < 24; k++) {
      uint64_t bit = 1ULL << ((ph + 5 * k + 1) / 3);
      mask[ph] |= bit;
      for (p = 0; p < 4; p++)
        if (patterns[p][k] > 0)
          positive[p][ph] |= bit;
    }
}

int main(void)
{
  int p, k;

  make();
  for (p = 0; p < 4; p++)
    for (k = 0; k < 24; k++)
      out_i("p", patterns[p][k] * 10 + data_patterns[p][k]);
  for (p = 0; p < 3; p++)
    out_u("m", mask[p]);
  for (p = 0; p < 4; p++)
    for (k = 0; k < 3; k++)
      out_u("s", positive[p][k]);
  return 0;
}
