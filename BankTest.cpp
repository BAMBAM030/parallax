#include "Bank.h"
#include <iostream>
using namespace px;
#define CHECK(x)                                                                                             \
  do {                                                                                                       \
    if (!(x)) {                                                                                              \
      std::cerr << titleAt(slot) << " failed: " << #x << " at " << __LINE__ << std::endl;                    \
      return 1;                                                                                              \
    }                                                                                                        \
  } while (0)
int main() {
  Core dsp;
  int rolls = 0, steps = 0, tests = 0;
  for (int slot = originalCount; slot < patches; slot++) {
    auto patch = preset(slot);
    bool bass = trance::library[slot - originalCount].style == trance::Roll;
    for (float v : patch)
      CHECK(std::isfinite(v));
    if (bass)
      rolls++;
    if (patch[Arp] != 0)
      steps++;
    for (int rate : {44100, 48000, 96000}) {
      const int bpm = slot < originalCount + trance::perGenre ? 150 : 145;
      int grid = std::lround(15. * rate / bpm);
      dsp.prepare(rate);
      dsp.update(patch, bpm);
      float peak = 0;
      if (bass) {
        for (int step = 0; step < 16; step++) {
          const int gate = grid * 3 / 4;
          float body = 0;
          for (int i = 0; i < grid; i++) {
            if (step % 4 && i == 0)
              dsp.midi(144, 30, step % 4 == 1 ? 90 : 116);
            if (i == gate)
              dsp.midi(128, 30, 0);
            auto s = dsp.next();
            CHECK(s[0] == s[1]);
            if (step % 4 == 0 || i >= grid - 32)
              CHECK(s[0] == 0);
            body = std::max(body, std::abs(s[0]));
          }
          if (step % 4)
            CHECK(body > .001f);
          peak = std::max(peak, body);
        }
      } else {
        for (int key : {54, 61, 66})
          dsp.midi(144, key, 98);
        for (int k = 0; k < rate * 2; k++) {
          if (k == rate / 2)
            dsp.midi(176, 1, 92);
          if (k == rate)
            dsp.midi(208, 79, 0);
          if (k == rate * 3 / 2)
            dsp.midi(176, 123, 0);
          for (float sample : dsp.next()) {
            CHECK(std::isfinite(sample) && std::abs(sample) <= 1.f);
            peak = std::max(peak, std::abs(sample));
          }
        }
      }
      CHECK(peak > .001f);
      tests++;
    }
  }
  std::cout << tests << " renders / " << rolls << " mono bass patches with 75% gates and kick gaps / "
            << steps << " host arps\n";
  return rolls == 6 && steps == 8 && tests == 96 ? 0 : 1;
}
