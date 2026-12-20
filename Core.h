#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
namespace px {
enum {
  Level,
  Source,
  Shape,
  Tune,
  Fine,
  Pan,
  Cut,
  Res,
  Filter,
  Attack,
  Decay,
  Hold,
  Release,
  Sweep,
  Drive,
  Grain,
  Stride,
  Tone = 4 * Stride,
  X,
  Y,
  Orbit,
  Motion,
  Rate,
  Width,
  Drift,
  Vibrato,
  Chorus,
  Delay,
  Feedback,
  Space,
  Size,
  Arp,
  Clock,
  Gate,
  Octaves,
  Gain,
  Mod,
  Count = Mod + 12
};
using Patch = std::array<float, Count>;
using Pair = std::array<float, 2>;
constexpr float tau = 6.28318530718f;
inline float sat(float x) { return std::clamp(x, 0.f, 1.f); }
inline float wrap(float x) { return x - std::floor(x); }
struct Audio {
  double rate = 48000;
  std::vector<float> mono;
  float at(double x) const {
    int n = int(mono.size());
    x -= std::floor(x / n) * n;
    int i = std::clamp(int(x), 0, n - 1);
    return mono[i] + float(x - i) * (mono[i + 1 < n ? i + 1 : 0] - mono[i]);
  }
};
struct Table {
  static constexpr int N = 2048;
  float wave[3][8][3][N + 1]{};
  Audio native[4];
  Table() {
    for (int band = 0; band < 8; band++)
      for (int k = 1; k <= (128 >> band); k++)
        for (int i = 0; i < N; i++) {
          float s = std::sin(tau * i * k / N) / k;
          for (int b = 0; b < 3; b++) {
            wave[b][band][0][i] += k == 1 ? s : 0;
            wave[b][band][1][i] += s * (b == 0   ? .58f
                                        : b == 1 ? (k % 2 ? 1.f : 0.f)
                                                 : (k % 5 == 1 ? 1.8f : .08f));
            wave[b][band][2][i] += s * (b == 0   ? (k % 3 ? .64f : -.5f)
                                        : b == 1 ? (k % 4 == 1 ? 1.f : -.3f)
                                                 : (.35f + 4 * std::exp(-.1f * (k - 9) * (k - 9))));
          }
        }
    for (int j = 0; j < 4; j++) {
      native[j].mono.resize(96000);
      for (int i = 0; i < 96000; i++) {
        float t = i / 48000.f, u = t * tau * 261.62556f;
        native[j].mono[i] =
            std::sin(t * 1.57079633f) *
            (.52f * std::sin(u + .6f * std::sin(t * 5)) + .31f * std::sin(u * (2.008f + j * .993f)) +
             .16f * std::sin(u * (5.01f + j * .71f) + std::sin(15 * t)));
      }
    }
  }
  float read(int bank, int band, float phase, float morph) const {
    auto &tab = wave[bank][band];
    int f = morph >= .5f;
    float x = phase * N;
    int i = std::min(N - 1, int(x));
    auto sample = [&](int h) { return tab[h][i] + (x - i) * (tab[h][i + 1] - tab[h][i]); };
    return sample(f) + (morph * 2 - f) * (sample(f + 1) - sample(f));
  }
};
struct Line {
  std::vector<float> buf;
  int pos = 0;
  void init(int n) {
    pos = 0;
    buf.assign(n, 0);
  }
  float tap(int delay) {
    int n = int(buf.size());
    return buf[(pos + n - std::clamp(delay, 1, n)) % n];
  }
  void put(float v) {
    buf[pos] = v;
    if (++pos == int(buf.size()))
      pos = 0;
  }
};
struct Voice {
  int key = -1, channel = 0;
  uint64_t stamp = 0;
  bool lifted = false, releasing = false;
  float velocity = 0;
  struct Lane {
    float amp = 0, phase = 0, fall = 0;
    bool peaked = false;
    float second = 0, ic1 = 0, ic2 = 0, ic3 = 0, ic4 = 0;
    float inc = 0, shape = 0, pan = 0, g = 0, ampMod = 1;
    int band = 0;
    double cursor = 0;
    bool triggered = false;
    float grainPhase[2] = {0, .5f};
    double readPos[2] = {};
  } lane[4];
};
struct Core {
  std::array<Voice, 16> voices{};
  uint64_t serial = 0;
  float sr = 48000;
  Patch p{};
  bool pedal[16]{};
  Table tables;
  const Audio *sample[4]{};
  Line echo[2], ensemble[2], room[4];
  float slow = 0, fast = 0, flutter = 0, bpm = 120;
  float wheel[16]{}, bend[16]{}, pressure[16]{};
  int tick = 0;
  uint32_t seed = 123;
  float noise() {
    seed = 1664525u * seed + 1013904223u;
    return (seed >> 8) / 8388608.f - 1.f;
  }
  struct Held {
    int count = 0, vel = 0;
  };
  Held keys[16][128]{};
  int held = 0;
  uint64_t stepno = 0;
  double countdown = 0, gateTime = 0;
  void releaseArp() {
    for (auto &v : voices)
      if (v.key >= 0)
        v.releasing = true;
    gateTime = 0;
  }
  void clearKeys() {
    for (auto &channel : keys)
      for (auto &key : channel)
        key = {};
    held = 0;
    countdown = gateTime = 0;
    stepno = 0;
  }
  void arpStep() {
    if (!held)
      return;
    if (gateTime > 0 && --gateTime <= 0)
      releaseArp();
    if (countdown <= 0) {
      releaseArp();
      constexpr float mult[] = {1, .5f, .25f, 1.f / 3, .125f};
      double duration = sr * 60.0 / bpm * mult[int(p[Clock])];
      countdown += duration;
      gateTime = duration * (.1 + .86 * p[Gate]);
      int n = held * (1 + int(p[Octaves])), i = int(stepno % n);
      if (p[Arp] == 2)
        i = n - 1 - i;
      if (p[Arp] == 3 && n > 1) {
        i = int(stepno % (2 * n - 2));
        if (i >= n)
          i = 2 * n - 2 - i;
      }
      if (p[Arp] == 4)
        i = int((noise() + 1) * .5f * n) % n;
      ++stepno;
      int oct = i / held;
      i %= held;
      bool found = false;
      for (int k = 0; k < 128 && !found; k++)
        for (int c = 0; c < 16; c++)
          if (keys[c][k].vel && i-- == 0) {
            start(c, std::min(127, k + 12 * oct), keys[c][k].vel);
            found = true;
            break;
          }
    }
    countdown -= 1;
  }
  void prepare(double rate) {
    clearKeys();
    sr = float(rate);
    voices = {};
    serial = 0;
    std::fill_n(pedal, 16, false);
    slow = fast = flutter = 0;
    tick = 0;
    seed = 123;
    for (auto &d : echo)
      d.init(int(sr * 2));
    for (auto &d : ensemble)
      d.init(int(sr * .06f));
    for (auto &d : room)
      d.init(int(sr * .18f));
    for (auto *a : {wheel, bend, pressure})
      std::fill_n(a, 16, 0);
  }
  void update(const Patch &data, double tempo) {
    if ((data[Arp] == 0) != (p[Arp] == 0)) {
      releaseArp();
      clearKeys();
    }
    p = data;
    bpm = std::clamp(float(tempo), 30.f, 350.f);
  }
  void start(int ch, int k, int velocity) {
    Voice *v = &voices[0];
    for (auto &u : voices) {
      if (u.key < 0) {
        v = &u;
        break;
      }
      if (u.releasing != v->releasing ? u.releasing : u.stamp < v->stamp)
        v = &u;
    }
    *v = {};
    v->key = k;
    v->channel = ch;
    v->stamp = ++serial;
    v->velocity = velocity / 127.f;
  }
  void midi(int status, int a, int b) {
    int ch = status & 15;
    int op = status & 240;
    if (op == 224)
      bend[ch] = (a + b * 128 - 8192) / 8192.f;
    if (op == 208)
      pressure[ch] = a / 127.f;
    if (op == 176 && a == 1)
      wheel[ch] = b / 127.f;
    if (p[Arp] != 0) {
      if (op == 144 || op == 128) {
        auto &h = keys[ch][a];
        if (op == 144 && b) {
          if (!h.vel)
            held++;
          h.count++;
          h.vel = b;
        } else if (h.count > 0 && --h.count == 0 && !pedal[ch]) {
          h.vel = 0;
          held--;
        }
        if (!held) {
          releaseArp();
          countdown = 0;
          stepno = 0;
        }
        return;
      }
      if (op == 176 && (a == 120 || a == 123 || (a == 64 && b < 64))) {
        for (auto &h : keys[ch])
          if (h.vel && (!h.count || a != 64)) {
            h = {};
            --held;
          }
        if (!held) {
          releaseArp();
          countdown = 0;
          stepno = 0;
        }
      }
    }
    if (op == 144 && b)
      start(ch, a, b);
    else if (op == 128 || op == 144) {
      Voice *hit = nullptr;
      for (auto &v : voices)
        if (v.key == a && v.channel == ch && !v.lifted && !v.releasing && (!hit || v.stamp < hit->stamp))
          hit = &v;
      if (hit) {
        hit->lifted = true;
        hit->releasing = !pedal[ch];
      }
    } else if (op == 176) {
      if (a == 64)
        pedal[ch] = b >= 64;
      if (a == 120 || a == 123)
        pedal[ch] = false;
      for (auto &v : voices)
        if (v.channel == ch) {
          if (a == 120)
            v.key = -1;
          else if (a == 123 || (v.lifted && !pedal[ch]))
            v.releasing = true;
        }
    }
  }
  void control(Voice &v, int j, const float *a) {
    auto &l = v.lane[j];
    float ph = slow + j * .173f;
    float lfo = std::sin(tau * ph), lfo2 = std::sin(tau * (fast + .11f * j));
    float src[] = {
        0, lfo, lfo2, v.velocity, wheel[v.channel], pressure[v.channel], 2 * p[X] - 1, 2 * p[Y] - 1, l.amp};
    float dest[6]{};
    for (int m = Mod; m < Count; m += 3)
      dest[int(p[m + 1])] += src[int(p[m])] * p[m + 2];
    float semis = v.key - 69 + a[Tune] + a[Fine] * .01f + 2 * bend[v.channel] + 12 * dest[3] +
                  .18f * p[Drift] * lfo2 + .55f * p[Vibrato] * std::sin(tau * flutter);
    l.inc = std::min(.45f, 440.f * std::exp2(semis / 12.f) / sr);
    l.band = std::clamp(int(std::ceil(std::log2(l.inc * 280.f))), 0, 7);
    l.shape = sat(a[Shape] + p[Motion] * .42f * lfo + dest[2]);
    l.pan = std::clamp(a[Pan] + dest[4] + .18f * p[Motion] * lfo2, -1.f, 1.f);
    float hz =
        std::min(sr * .43f, 30 * std::exp2(9.3f * sat(a[Cut] + (p[Tone] - .5f) * .85f + a[Sweep] * l.amp +
                                                      .17f * p[Motion] * lfo2 + dest[1])));
    l.g = std::tan(tau * .5f * hz / sr);
    float x = (j & 1) ? p[X] : 1 - p[X], y = (j & 2) ? p[Y] : 1 - p[Y];
    l.ampMod = std::clamp(1 + dest[5], 0.f, 2.f) * (1 + p[Orbit] * (2 * std::sqrt(x * y) - 1));
  }
  float source(Voice::Lane &l, int j, const float *a) {
    int mode = int(a[Source]);
    l.phase = wrap(l.phase + l.inc);
    l.second = wrap(l.second + l.inc * (1 + .013f * p[Width]));
    auto osc = [&](float ph) {
      switch (mode) {
      case 3:
        return std::sin(tau * ph + 7 * l.shape * std::sin(2 * tau * ph));
      case 4:
        return std::sin(tau * ph) * std::sin(tau * ph * 3 + 4 * l.shape * std::sin(tau * ph));
      default:
        return tables.read(mode, l.band, ph, l.shape);
      }
    };
    if (mode < 5)
      return (osc(l.phase) + .65f * p[Width] * osc(l.second)) / (1 + .65f * p[Width]);
    if (mode == 5)
      return noise();
    auto &wav = sample[j] ? *sample[j] : tables.native[j];
    double step = l.inc * wav.rate / 261.625565;
    double n = double(wav.mono.size());
    if (!l.triggered) {
      l.triggered = true;
      l.cursor = l.shape * n;
      l.readPos[0] = l.readPos[1] = l.cursor;
    }
    if (mode == 6) {
      float s = wav.at(l.cursor);
      l.cursor += step;
      if (l.cursor >= n)
        l.cursor = std::fmod(l.cursor, n);
      return s;
    }
    float sum = 0;
    for (int g = 0; g < 2; g++) {
      auto &u = l.grainPhase[g];
      sum += wav.at(l.readPos[g]) * (.5f - .5f * std::cos(tau * u));
      l.readPos[g] += step;
      u += 1 / (sr * (.012f + .32f * a[Grain] * a[Grain]));
      if (u >= 1) {
        u -= 1;
        l.readPos[g] = n * (l.shape + noise() * .06f * a[Grain]);
      }
    }
    return sum;
  }
  Pair effects(Pair dry) {
    Pair wet{}, e{};
    float sum = 0;
    float r[4];
    for (int i = 0; i < 4; i++) {
      r[i] = room[i].tap(int(sr * (.0311f + .00931f * i) * (.55f + 1.6f * p[Size])));
      sum += r[i] * .5f;
    }
    for (int i = 0; i < 4; i++)
      room[i].put(.27f * dry[i % 2] + (.48f + .43f * p[Size]) * (sum - r[i]));
    for (int i = 0; i < 2; i++)
      e[i] = echo[i].tap(int(sr * 60.f / bpm * (i ? .75f : .5f)));
    for (int i = 0; i < 2; i++) {
      float time = sr * (.018f + .004f * std::sin(tau * (fast + i * .33f)));
      int t = int(time);
      float ch = ensemble[i].tap(t) * (1 - (time - t)) + ensemble[i].tap(t + 1) * (time - t);
      ensemble[i].put(dry[i]);
      echo[i].put(dry[i] + e[1 - i] * p[Feedback] * .86f);
      wet[i] =
          std::tanh((dry[i] + p[Chorus] * ch * .55f + e[i] * p[Delay] * .65f + p[Space] * (r[i] + r[i + 2])) *
                    p[Gain] * 1.55f);
    }
    return wet;
  }
  Pair next() {
    if (p[Arp] != 0)
      arpStep();
    Pair out{};
    slow = wrap(slow + (.035f + 6 * p[Rate] * p[Rate]) / sr);
    fast = wrap(fast + .293f / sr);
    flutter = wrap(flutter + 5.25f / sr);
    tick = (tick + 1) % 16;
    for (auto &v : voices)
      if (v.key >= 0) {
        bool alive = false;
        for (int j = 0; j < 4; j++) {
          auto *a = p.data() + Stride * j;
          auto &l = v.lane[j];
          if (v.releasing)
            l.amp = std::max(0.f, l.amp - l.fall);
          else {
            if (!l.peaked) {
              l.amp = sat(l.amp + 1 / (sr * (.001f + 4 * a[Attack] * a[Attack])));
              l.peaked = l.amp >= 1;
            } else
              l.amp += (a[Hold] - l.amp) / (sr * (.005f + 1.5f * a[Decay] * a[Decay]));
            l.fall = l.amp / (sr * (.005f + 6 * a[Release] * a[Release]));
          }
          alive |= l.amp > 0;
          if (a[Level] <= 0 || l.amp <= 0)
            continue;
          if (!tick || l.inc == 0)
            control(v, j, a);
          float x = source(l, j, a);
          if (a[Drive] > 0)
            x = std::tanh(x * (1 + 5 * a[Drive]));
          auto svf = [&](float in, float &z1, float &z2, int type) {
            float g = l.g, k = 1.96f - 1.82f * a[Res];
            float band = (z1 + g * (in - z2)) / (1 + g * (g + k)), low = z2 + g * band;
            z1 = 2 * band - z1;
            z2 = 2 * low - z2;
            switch (type) {
            case 1:
              return band;
            case 2:
              return in - k * band - low;
            case 3:
              return in - k * band;
            default:
              return low;
            }
          };
          float filtered = svf(x, l.ic1, l.ic2, int(a[Filter]));
          if (a[Filter] == 4)
            filtered = svf(filtered, l.ic3, l.ic4, 0);
          float y = .105f * filtered * a[Level] * l.amp * v.velocity * l.ampMod;
          out[0] += y * (1 - l.pan);
          out[1] += y * (1 + l.pan);
        }
        if (!alive && v.releasing)
          v.key = -1;
      }
    return effects(out);
  }
};
} // namespace px