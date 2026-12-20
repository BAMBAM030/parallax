#include <iostream>
#include <cassert>
#include <cstdlib>
#include "Core.h"
#define require(x)                                                                                           \
  do {                                                                                                       \
    if (!(x)) {                                                                                              \
      std::cerr << "FAILED " << #x << " at " << __LINE__ << std::endl;                                       \
      exit(1);                                                                                               \
    }                                                                                                        \
  } while (0)
using namespace px;
int main() {
  Core synth;
  Patch p{};
  p[Gain] = .65f;
  p[Level] = .8f;
  p[Cut] = 1;
  p[Hold] = 1;
  p[Tone] = .5f;
  p[X] = p[Y] = .5f;
  synth.prepare(48000);
  synth.update(p, 120);
  require(synth.next()[0] == 0);
  synth.midi(144, 60, 115);
  double e = 0;
  for (int i = 0; i < 20000; i++) {
    auto s = synth.next();
    e += s[0] * s[0];
  }
  require(e > .01);
  synth.midi(128, 60, 0);
  for (int i = 0; i < 48000; i++)
    synth.next();
  require(synth.next()[0] == 0);
  std::cout << "voice energy " << e << std::endl;
  p[Shape] = .43f;
  p[Pan] = 0;
  p[Gain] = .65f;
  p[Cut] = .7f;
  auto render = [&](Patch q) {
    synth.prepare(48000);
    synth.update(q, 120);
    synth.midi(144, 60, 115);
    std::vector<float> r;
    double total = 0;
    for (int i = 0; i < 24576; i++) {
      auto f = synth.next();
      require(std::isfinite(f[0]) && std::abs(f[0]) <= 1);
      total += f[0] * f[0];
      r.push_back(f[0]);
    }
    require(total > .0001);
    return r;
  };
  auto modes = [&](int n, int id) {
    std::vector<std::vector<float>> bank;
    for (int i = 0; i < n; i++) {
      auto q = p;
      q[id] = i;
      auto r = render(q);
      for (auto &old : bank)
        require(old != r);
      bank.push_back(r);
    }
  };
  modes(8, Source);
  modes(5, Filter);
  auto base = render(p);
  for (int id : {Tone, Width, Drift, Vibrato, Motion, Delay, Space, Chorus, Drive, Sweep, Res, Shape}) {
    auto q = p;
    q[id] = .86f;
    require(render(q) != base);
  }
  p[Orbit] = 1;
  p[X] = 0;
  p[Y] = 0;
  auto near = render(p);
  p[X] = .85;
  require(render(p) != near);
  p[Orbit] = 0;
  for (int k = 0; k < 4; k++) {
    auto q = p;
    q[Mod + 3 * k] = 1;
    q[Mod + 3 * k + 1] = 1;
    q[Mod + 3 * k + 2] = -.6f;
    require(render(q) != base);
  }
  auto boosted = p;
  boosted[Mod] = 3;
  boosted[Mod + 1] = 5;
  boosted[Mod + 2] = .5f;
  require(render(boosted) != base);
  auto q = p;
  q[Arp] = 1;
  q[Clock] = 2;
  q[Gate] = .35f;
  synth.prepare(48000);
  synth.update(q, 120);
  synth.midi(144, 60, 95);
  synth.midi(144, 64, 100);
  for (int i = 0; i < 5800; i++)
    synth.next();
  require(synth.next()[0] == 0);
  for (int i = 0; i < 400; i++)
    synth.next();
  require(synth.next()[0] != 0);
  synth.midi(176, 123, 0);
  for (int i = 0; i < 18000; i++)
    synth.next();
  require(synth.next()[0] == 0);
  synth.update(p, 120);
  synth.midi(144, 60, 90);
  synth.midi(144, 60, 100);
  synth.midi(128, 60, 0);
  for (int i = 0; i < 800; i++)
    synth.next();
  require(synth.next()[0] != 0);
  synth.midi(176, 64, 127);
  synth.midi(128, 60, 0);
  for (int i = 0; i < 1000; i++)
    synth.next();
  require(synth.next()[0] != 0);
  synth.midi(176, 64, 0);
  for (int i = 0; i < 2000; i++)
    synth.next();
  require(synth.next()[0] == 0);
  auto silentAfterRetrigger = [&](bool disableArp) {
    auto patch = p;
    patch[Hold] = 1;
    patch[Release] = .1f;
    patch[Arp] = disableArp ? 1 : 0;
    synth.prepare(48000);
    synth.update(patch, 120);
    synth.midi(144, 60, 100);
    for (int i = 0; i < 800; i++)
      synth.next();
    require(synth.next()[0] != 0);
    if (disableArp) {
      patch[Arp] = 0;
      synth.update(patch, 120);
    } else
      synth.midi(176, 123, 0);
    synth.midi(144, 60, 100);
    for (int i = 0; i < 800; i++)
      synth.next();
    synth.midi(128, 60, 0);
    for (int i = 0; i < 2700; i++)
      synth.next();
    require(synth.next()[0] != 0); // Only the retrigger's release tail remains.
    for (int i = 0; i < 2000; i++)
      synth.next();
    for (int i = 0; i < 128; i++) {
      auto s = synth.next();
      if (s[0] != 0 || s[1] != 0)
        return false;
    }
    return true;
  };
  require(silentAfterRetrigger(true));  // Arp shutdown
  require(silentAfterRetrigger(false)); // CC123
  std::cout << "sources / filters / macro / matrix OK\n";
}
