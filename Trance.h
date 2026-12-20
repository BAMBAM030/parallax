#pragma once
#include "Core.h"
namespace px::trance {
// Values are expressed in panel units (percent, semitones, milliseconds).
enum Wave { Prism, Hollow, Alloy, FM, Ring, Noise, Sample, Cloud };
enum Mode { Low, Band, High, Notch, Steep };
struct Layer {
  Wave wave;
  int tune, level, shape;
  Mode filter;
  int cutoff, res, sweep, drive;
};
struct Env {
  int attack, decay, sustain, release;
};
struct Air {
  int motion, rate, unison, chorus, echo, feedback, space, size;
};
struct Steps {
  int direction = 0, clock = 2, gate = 56, octaves = 1;
};
enum Style { Roll, Acid, Reed, Strike, Pulse, Dive, Rise, Mist };
struct Recipe {
  const char *title;
  Style style;
  Layer body, colour, edge, air;
  Env env;
  Air fx;
  Steps arp{};
};
constexpr Recipe library[] = {
    {"Psy / Bass - Quartz Roll",
     Roll,
     {Prism, 0, 84, 2, Low, 29, 9, 10, 5},
     {Hollow, 0, 57, 43, Steep, 21, 32, 37, 25},
     {FM, 12, 21, 16, Band, 45, 21, 24, 11},
     {Alloy, 24, 9, 55, High, 50, 9, 8, 14},
     {2, 23, 70, 13},
     {0, 20, 0, 0, 0, 0, 0, 35}},
    {"Psy / Bass - Dry Voltage",
     Roll,
     {Hollow, 0, 78, 8, Low, 29, 12, 7, 11},
     {Prism, 0, 68, 62, Steep, 14, 43, 48, 46},
     {Ring, 0, 24, 32, Band, 42, 39, 15, 15},
     {FM, 24, 8, 38, Low, 50, 27, 23, 9},
     {2, 14, 61, 10},
     {0, 30, 0, 0, 0, 0, 0, 30}},
    {"Psy / Bass - Root Pressure",
     Roll,
     {Prism, 0, 86, 0, Low, 30, 10, 12, 2},
     {FM, 0, 43, 12, Low, 24, 20, 20, 21},
     {Alloy, 12, 32, 36, Steep, 27, 54, 28, 33},
     {Hollow, 24, 13, 83, Band, 54, 25, -14, 14},
     {3, 34, 78, 16},
     {0, 14, 0, 0, 0, 0, 0, 20}},
    {"Psy / Bass - Teflon Snap",
     Roll,
     {Prism, 0, 75, 4, Low, 26, 6, 13, 8},
     {Alloy, 0, 59, 76, Steep, 23, 25, 36, 32},
     {Hollow, 12, 38, 54, Low, 31, 37, 32, 21},
     {Ring, 12, 13, 59, Band, 57, 33, 12, 2},
     {2, 18, 55, 11},
     {0, 10, 0, 0, 0, 0, 0, 22}},
    {"Psy / Lead - Mantis Call",
     Acid,
     {Hollow, 0, 73, 58, Low, 33, 76, 41, 36},
     {FM, 0, 42, 29, Band, 58, 45, -17, 22},
     {Prism, 12, 32, 60, Steep, 39, 31, 26, 19},
     {Ring, 12, 12, 20, High, 55, 18, -15, 5},
     {3, 78, 33, 65},
     {37, 61, 13, 8, 31, 42, 10, 48}},
    {"Psy / Lead - Vector Fold",
     Reed,
     {FM, 0, 65, 34, Low, 59, 37, 14, 15},
     {Prism, 0, 50, 41, Notch, 51, 18, 28, 25},
     {Alloy, -12, 32, 76, High, 44, 31, 17, 20},
     {Hollow, 12, 25, 58, Band, 62, 61, -26, 0},
     {9, 139, 68, 106},
     {56, 28, 32, 23, 23, 44, 19, 63}},
    {"Psy / Stab - Bamboo FM",
     Strike,
     {FM, 0, 80, 19, Low, 47, 37, 32, 5},
     {Hollow, -12, 32, 54, Low, 49, 15, 9, 12},
     {Ring, 12, 26, 33, Band, 63, 48, -22, 9},
     {Noise, 0, 9, 0, Band, 70, 37, -17, 0},
     {2, 45, 3, 48},
     {12, 33, 0, 0, 21, 38, 16, 41}},
    {"Psy / Stab - Laser Teeth",
     Strike,
     {Alloy, 0, 67, 83, Steep, 39, 61, 44, 38},
     {Ring, 0, 46, 58, Notch, 69, 21, -34, 11},
     {FM, 12, 31, 39, High, 47, 34, 14, 0},
     {Prism, 24, 17, 75, Band, 69, 62, 12, 7},
     {1, 21, 6, 27},
     {26, 65, 7, 4, 14, 27, 7, 28}},
    {"Psy / Arp - Ion Ladder",
     Pulse,
     {Prism, 0, 72, 66, Steep, 31, 62, 42, 17},
     {Hollow, 12, 36, 38, Low, 56, 33, 30, 8},
     {FM, 0, 22, 17, Band, 63, 45, -18, 13},
     {Noise, 0, 5, 0, High, 64, 25, 16, 0},
     {3, 38, 24, 26},
     {23, 37, 18, 6, 39, 45, 13, 41},
     {1, 2, 54, 1}},
    {"Psy / Arp - Beetle Dice",
     Pulse,
     {FM, 0, 65, 30, Band, 48, 55, 20, 17},
     {Prism, -12, 43, 24, Steep, 50, 31, 23, 13},
     {Ring, 12, 25, 37, High, 49, 42, 4, 7},
     {Cloud, 0, 22, 66, Low, 70, 26, -20, 10},
     {2, 30, 9, 35},
     {59, 27, 4, 9, 34, 52, 16, 55},
     {4, 2, 31, 2}},
    {"Psy / Arp - Nano Swarm",
     Pulse,
     {Hollow, 0, 70, 51, Low, 47, 36, 23, 21},
     {Alloy, 0, 47, 73, Steep, 42, 35, 31, 26},
     {FM, 12, 25, 38, Band, 58, 58, -19, 0},
     {Ring, 24, 9, 25, High, 53, 24, 16, 0},
     {1, 16, 16, 13},
     {29, 71, 9, 5, 21, 33, 7, 24},
     {3, 4, 45, 1}},
    {"Psy / FX - Plasma Drop",
     Dive,
     {FM, 0, 71, 50, Low, 38, 51, 44, 24},
     {Ring, 12, 49, 67, Band, 54, 66, 19, 17},
     {Alloy, -12, 37, 87, High, 34, 13, 10, 28},
     {Noise, 0, 9, 0, Band, 46, 66, 38, 0},
     {1, 114, 0, 140},
     {37, 48, 6, 7, 51, 61, 26, 65}},
    {"Psy / FX - Vacuum Bloom",
     Rise,
     {Prism, 0, 46, 62, Band, 28, 78, 49, 17},
     {Cloud, 12, 58, 32, Low, 44, 41, 31, 3},
     {Ring, 0, 34, 47, Notch, 57, 41, 19, 23},
     {Noise, 0, 29, 0, Band, 33, 71, 45, 7},
     {1140, 510, 89, 560},
     {21, 20, 27, 24, 37, 55, 41, 68}},
    {"Psy / FX - Frog Circuit",
     Dive,
     {Hollow, -12, 66, 56, Steep, 27, 77, 37, 26},
     {FM, 0, 48, 67, Band, 40, 62, 29, 12},
     {Prism, 0, 34, 51, Band, 38, 59, 25, 13},
     {Noise, 0, 12, 0, Band, 54, 48, -17, 9},
     {6, 57, 4, 90},
     {62, 92, 0, 0, 29, 40, 15, 47}},
    {"Psy / Atmos - Spore Drift",
     Mist,
     {Cloud, 0, 65, 53, Low, 51, 24, 20, 5},
     {Ring, -12, 31, 37, Band, 41, 62, 14, 12},
     {Hollow, -12, 47, 26, Low, 36, 26, 18, 5},
     {Noise, 0, 17, 0, Band, 53, 69, -17, 0},
     {710, 590, 74, 2450},
     {70, 14, 18, 38, 36, 57, 62, 83}},
    {"Psy / Atmos - Dark Canopy",
     Mist,
     {Alloy, -12, 62, 70, Low, 32, 10, 24, 14},
     {FM, 0, 34, 26, Band, 43, 57, 21, 6},
     {Cloud, 12, 42, 71, Notch, 56, 32, -17, 0},
     {Ring, 0, 19, 45, Band, 54, 72, -17, 12},
     {365, 850, 56, 1720},
     {44, 24, 27, 26, 41, 66, 49, 80}},
    {"Goa / Bass - Anjuna Twin",
     Roll,
     {Hollow, 0, 77, 6, Low, 30, 7, 10, 6},
     {Prism, 0, 56, 50, Low, 19, 46, 38, 24},
     {Hollow, 12, 33, 43, Steep, 28, 42, 29, 19},
     {Alloy, 12, 10, 61, Band, 54, 18, 12, 4},
     {3, 39, 72, 18},
     {0, 15, 0, 0, 0, 0, 0, 25}},
    {"Goa / Bass - Copper Bounce",
     Roll,
     {Prism, 0, 80, 7, Low, 32, 8, 6, 4},
     {Hollow, 0, 54, 83, Steep, 24, 59, 33, 25},
     {FM, 12, 19, 15, Low, 36, 21, 31, 12},
     {Prism, 24, 14, 60, Band, 58, 37, -15, 9},
     {2, 28, 58, 15},
     {0, 25, 0, 0, 0, 0, 0, 20}},
    {"Goa / Acid - Chapora 93",
     Acid,
     {Prism, 0, 84, 52, Steep, 22, 78, 53, 41},
     {Hollow, 0, 38, 51, Low, 28, 63, 36, 18},
     {Prism, 12, 24, 47, Band, 52, 41, 9, 13},
     {Ring, 0, 9, 22, High, 47, 20, 16, 15},
     {2, 94, 18, 47},
     {14, 22, 5, 0, 33, 47, 8, 36}},
    {"Goa / Acid - Liquid Coil",
     Acid,
     {Hollow, 0, 74, 69, Low, 32, 87, 36, 25},
     {Alloy, 0, 55, 50, Steep, 23, 52, 42, 29},
     {FM, 12, 21, 24, Band, 54, 37, 19, 8},
     {Prism, -12, 22, 44, Low, 31, 27, 21, 16},
     {4, 139, 33, 83},
     {35, 33, 13, 7, 43, 52, 15, 52}},
    {"Goa / Lead - Sun Temple",
     Reed,
     {Prism, 0, 70, 47, Low, 62, 32, 18, 21},
     {Hollow, 0, 54, 42, Low, 58, 19, 24, 15},
     {Alloy, 12, 31, 56, Steep, 55, 38, 19, 18},
     {Prism, -12, 28, 37, Low, 44, 20, 14, 14},
     {16, 210, 76, 187},
     {16, 18, 56, 33, 34, 42, 27, 57}},
    {"Goa / Lead - Sitar Wire",
     Strike,
     {FM, 0, 67, 15, Low, 43, 36, 34, 18},
     {Alloy, 0, 47, 71, Band, 48, 64, 17, 9},
     {Prism, 12, 31, 72, Steep, 54, 36, 22, 21},
     {Ring, 12, 23, 21, Band, 66, 59, -32, 9},
     {3, 163, 22, 155},
     {12, 30, 14, 21, 42, 49, 23, 61}},
    {"Goa / Lead - Astral Reed",
     Reed,
     {Hollow, 0, 76, 51, Low, 53, 22, 16, 11},
     {FM, 0, 44, 14, Band, 48, 47, 19, 13},
     {Hollow, 12, 26, 29, Low, 61, 28, -12, 5},
     {Noise, 0, 9, 0, Band, 56, 48, 12, 0},
     {37, 140, 71, 164},
     {20, 26, 24, 24, 36, 47, 30, 66}},
    {"Goa / Pluck - Amber Rain",
     Strike,
     {Prism, 0, 67, 33, Steep, 28, 48, 45, 11},
     {Sample, 12, 41, 45, Low, 72, 10, 9, 0},
     {FM, 0, 33, 10, Low, 53, 33, 23, 2},
     {Ring, 12, 17, 25, High, 51, 25, 2, 7},
     {3, 96, 4, 154},
     {9, 19, 17, 15, 48, 58, 35, 68}},
    {"Goa / Pluck - Lotus String",
     Strike,
     {Hollow, 0, 72, 63, Low, 45, 31, 21, 15},
     {Alloy, 12, 44, 43, Band, 57, 26, 27, 7},
     {Cloud, 0, 35, 47, Low, 65, 22, -13, 8},
     {Prism, -12, 24, 23, Steep, 35, 17, 21, 2},
     {6, 135, 12, 121},
     {23, 34, 23, 29, 32, 41, 24, 53}},
    {"Goa / Arp - Mandala Steps",
     Pulse,
     {Prism, 0, 71, 43, Steep, 28, 58, 43, 21},
     {Hollow, 0, 48, 50, Low, 42, 35, 30, 17},
     {Alloy, 12, 24, 66, Band, 57, 51, 12, 8},
     {FM, 12, 13, 17, High, 44, 16, 17, 5},
     {2, 59, 27, 46},
     {18, 19, 14, 17, 51, 44, 22, 52},
     {3, 2, 68, 1}},
    {"Goa / Arp - Sun Spiral",
     Pulse,
     {Hollow, 0, 70, 51, Low, 46, 32, 32, 19},
     {Prism, 12, 51, 39, Steep, 42, 41, 26, 16},
     {Ring, 0, 22, 29, Band, 58, 53, 15, 12},
     {Alloy, 12, 21, 55, High, 62, 13, -14, 8},
     {3, 44, 38, 35},
     {28, 27, 23, 20, 45, 52, 20, 60},
     {1, 2, 59, 2}},
    {"Goa / Arp - Reverse Glyph",
     Pulse,
     {Alloy, 0, 68, 75, Low, 48, 48, 28, 22},
     {FM, 0, 45, 13, Band, 56, 42, -18, 12},
     {Hollow, -12, 38, 51, Steep, 36, 26, 29, 28},
     {Prism, 12, 21, 58, High, 47, 22, 19, 7},
     {4, 46, 24, 39},
     {38, 24, 9, 16, 50, 43, 21, 58},
     {2, 2, 49, 1}},
    {"Goa / Arp - Triplet Mirage",
     Pulse,
     {FM, 0, 63, 23, Low, 58, 24, 24, 9},
     {Prism, 0, 48, 37, Steep, 42, 52, 35, 13},
     {Cloud, 12, 33, 56, Low, 67, 22, 15, 5},
     {Hollow, 12, 24, 56, Band, 60, 41, -24, 7},
     {7, 75, 36, 61},
     {24, 28, 28, 23, 32, 41, 26, 62},
     {3, 3, 63, 1}},
    {"Goa / Arp - Monsoon Gate",
     Pulse,
     {Prism, 0, 65, 61, Low, 51, 34, 22, 15},
     {Hollow, 12, 49, 42, Steep, 37, 55, 32, 12},
     {Alloy, 0, 33, 63, Notch, 57, 26, 27, 18},
     {Noise, 0, 5, 0, High, 63, 12, 11, 0},
     {5, 82, 44, 67},
     {44, 16, 32, 17, 43, 60, 19, 60},
     {1, 1, 36, 0}},
    {"Goa / Pad - Blue Banyan",
     Mist,
     {Hollow, 0, 68, 38, Low, 47, 27, 17, 4},
     {Prism, 0, 56, 44, Low, 52, 21, 17, 7},
     {Cloud, 12, 33, 48, High, 36, 14, 11, 0},
     {FM, -12, 30, 9, Low, 33, 21, 14, 7},
     {415, 850, 71, 2230},
     {30, 17, 52, 48, 33, 45, 60, 82}},
    {"Goa / Pad - Dawn Ritual",
     Mist,
     {Prism, 0, 62, 27, Steep, 48, 22, 21, 11},
     {Cloud, 0, 59, 55, Low, 62, 14, 13, 2},
     {Alloy, -12, 39, 32, Low, 36, 14, 22, 5},
     {Hollow, 12, 36, 39, Band, 62, 32, -16, 3},
     {870, 720, 81, 3130},
     {43, 10, 37, 39, 39, 54, 67, 89}},
};
constexpr int count = sizeof(library) / sizeof(*library);
constexpr int perGenre = 16;
static_assert(count == 2 * perGenre);
inline Patch make(int index) {
  const auto &r = library[index];
  Patch p{};
  const bool bass = r.style == Roll, narrow = bass || r.style == Acid;
  const Layer lanes[] = {r.body, r.colour, r.edge, r.air};
  const float pan[] = {0, -.34f, .38f, .19f};
  const float fine[] = {0, -6, 5, 2};
  auto pct = [](int n) { return n * .01f; };
  for (int j = 0; j < 4; j++) {
    auto &l = lanes[j];
    auto a = p.data() + j * Stride;
    auto env = r.env;
    if (bass) {
      if (j == 0) {
        env.sustain = 81;
        env.decay = 47;
      }
      if (j == 2)
        env = {1, 14, 9, 8};
      if (j == 3)
        env = {1, 6, 0, 6};
    } else if (r.style == Mist || r.style == Rise) {
      if (j == 1)
        env.attack = env.attack * 3 / 2;
      if (j == 2)
        env.attack = env.attack / 2;
      if (j == 3) {
        env.attack = env.attack * 2;
        env.release = env.release / 2;
      }
    } else if (j == 3)
      env = {2, 18, 3, 33};
    else if (j == 2) {
      env.decay = std::max(6, env.decay / 2);
      env.sustain /= 2;
    }
    a[Level] = pct(l.level);
    a[Source] = l.wave;
    a[Shape] = pct(l.shape);
    a[Tune] = l.tune;
    a[Fine] = narrow ? 0 : fine[j];
    a[Pan] = bass ? 0 : pan[j] * (narrow ? .3f : 1.f);
    a[Filter] = l.filter;
    a[Cut] = pct(l.cutoff);
    a[Res] = pct(l.res);
    a[Sweep] = pct(l.sweep);
    a[Drive] = pct(l.drive);
    a[Attack] = std::sqrt((env.attack - 1) / 4000.f);
    a[Decay] = std::sqrt((env.decay - 5) / 1500.f);
    a[Hold] = pct(env.sustain);
    a[Release] = std::sqrt((env.release - 5) / 6000.f);
    a[Grain] = r.style == Mist ? .73f : r.style == Pulse ? .19f : .38f;
  }
  auto f = r.fx;
  p[Tone] = p[X] = p[Y] = .5f;
  p[Orbit] = bass ? .32f : .84f;
  p[Gain] = .66f;
  p[Motion] = pct(f.motion);
  p[Rate] = pct(f.rate);
  p[Width] = pct(f.unison);
  p[Chorus] = pct(f.chorus);
  p[Delay] = pct(f.echo);
  p[Feedback] = pct(f.feedback);
  p[Space] = pct(f.space);
  p[Size] = pct(f.size);
  p[Drift] = r.style == Mist ? .41f : r.style == Reed ? .19f : 0;
  p[Vibrato] = r.style == Reed ? .12f : 0;
  p[Arp] = r.arp.direction;
  p[Clock] = r.arp.clock;
  p[Gate] = pct(r.arp.gate);
  p[Octaves] = r.arp.octaves;
  auto route = [&](int slot, int from, int to, float depth) {
    int m = Mod + 3 * slot;
    p[m] = from;
    p[m + 1] = to;
    p[m + 2] = depth;
  };
  route(0, 4, 1, bass ? .14f : .29f); // Mod wheel -> filter
  route(1, 5, 2, bass ? .08f : .22f); // Channel pressure -> timbre
  switch (r.style) {
  case Roll:
    route(2, 3, 1, .05f);
    route(3, 6, 2, .07f);
    break;
  case Acid:
    route(2, 3, 1, .13f);
    route(3, 1, 1, .10f);
    break;
  case Reed:
    route(2, 2, 2, .13f);
    route(3, 7, 1, .16f);
    break;
  case Strike:
    route(2, 3, 2, .13f);
    route(3, 8, 1, .09f);
    break;
  case Pulse:
    route(2, 1, 1, .12f);
    route(3, 2, 4, .18f);
    break;
  case Dive:
    route(2, 8, 3, .94f);
    route(3, 1, 2, -.18f);
    break;
  case Rise:
    route(2, 8, 3, .96f);
    route(3, 1, 4, .38f);
    break;
  case Mist:
    route(2, 2, 4, .32f);
    route(3, 1, 1, .16f);
    break;
  }
  return p;
}
} // namespace px::trance
