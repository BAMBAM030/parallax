#pragma once
#include "Core.h"
#include "Trance.h"
namespace px {
struct Sound {
  const char *title;
  int src[4];
  int tune[4];
  float level[4];
  float attack, release, cut, motion, space;
  int arp;
};
constexpr Sound sounds[] = {
    {"Pad / Polar Bloom", {0, 1, 7, 3}, {0, 12, 0, -12}, {.82, .36, .48, .44}, .25, .68, .66, .54, .67, 0},
    {"Pad / Velvet Engine", {1, 0, 2, 1}, {0, 0, 7, -12}, {.7, .45, .34, .47}, .4, .74, .53, .26, .56, 0},
    {"Pad / Cobalt Choir", {7, 7, 3, 1}, {0, 12, -12, 7}, {.79, .4, .35, .3}, .49, .8, .71, .64, .85, 0},
    {"Pad / Gold Leaf", {3, 2, 0, 5}, {0, 12, -12, 24}, {.74, .47, .42, .09}, .12, .66, .69, .36, .62, 0},
    {"Atmos / Root Network",
     {7, 5, 4, 0},
     {-12, 0, -24, -12},
     {.7, .24, .46, .39},
     .45,
     .78,
     .45,
     .93,
     .8,
     0},
    {"Atmos / Slow Aurora", {6, 7, 1, 2}, {0, 7, -12, 19}, {.56, .63, .35, .3}, .62, .92, .72, .69, .92, 0},
    {"Atmos / Salt Wind", {5, 7, 3, 6}, {0, 12, 0, -12}, {.32, .56, .45, .33}, .3, .73, .61, .8, .8, 0},
    {"Atmos / Night Insects",
     {4, 5, 3, 7},
     {12, 0, 19, -12},
     {.41, .2, .29, .52},
     .17,
     .77,
     .71,
     .94,
     .71,
     0},
    {"Bass / Forest Runner", {0, 1, 3, 5}, {0, -12, 0, 0}, {.85, .56, .24, .04}, 0, .07, .29, .07, .01, 0},
    {"Bass / Rubber Wood", {1, 3, 0, 4}, {0, 0, -12, 12}, {.8, .4, .55, .18}, 0, .11, .34, .19, 0, 0},
    {"Bass / Twin Reactor", {2, 0, 0, 3}, {0, 0, -12, 0}, {.63, .65, .55, .25}, .02, .16, .44, .47, .02, 0},
    {"Bass / Iron Pulse", {3, 0, 4, 2}, {0, -12, 0, 12}, {.76, .65, .32, .13}, 0, .07, .39, .2, 0, 0},
    {"Lead / Acid Mantis", {0, 1, 4, 2}, {0, 0, 12, 7}, {.77, .44, .27, .15}, .02, .21, .53, .43, .21, 0},
    {"Lead / Chromatic Reed", {1, 3, 6, 5}, {0, 12, 0, 0}, {.8, .27, .41, .07}, .09, .27, .69, .22, .35, 0},
    {"Lead / Liquid Glass", {3, 4, 0, 7}, {0, 12, 0, -12}, {.7, .27, .5, .21}, .04, .23, .74, .39, .27, 0},
    {"Lead / Goa Lantern", {2, 0, 1, 3}, {0, 0, 7, -12}, {.77, .6, .35, .4}, .025, .18, .65, .41, .22, 0},
    {"Keys / Felt & Wire", {6, 3, 1, 5}, {0, 12, 0, 0}, {.77, .51, .42, .05}, .02, .41, .62, .08, .37, 0},
    {"Keys / Copper Tines", {3, 4, 0, 6}, {0, 19, -12, 12}, {.89, .32, .31, .25}, 0, .34, .76, .14, .41, 0},
    {"Keys / Rain Bells", {3, 2, 7, 4}, {12, 0, 0, 19}, {.6, .33, .41, .26}, .01, .57, .79, .27, .67, 0},
    {"Keys / Ash Marimba", {1, 6, 3, 5}, {0, -12, 12, 0}, {.8, .46, .4, .07}, .01, .22, .53, .15, .25, 0},
    {"Arp / Canopy Steps", {0, 3, 7, 1}, {0, 12, 0, -12}, {.74, .31, .29, .44}, .02, .18, .47, .52, .33, 3},
    {"Arp / Helix", {2, 0, 4, 3}, {0, 12, 7, -12}, {.82, .45, .3, .38}, 0, .13, .69, .37, .31, 1},
    {"Arp / Ice Crystals", {6, 7, 3, 5}, {12, 0, 19, 0}, {.71, .41, .28, .05}, .04, .25, .78, .34, .55, 2},
    {"Arp / Spore Code", {4, 1, 3, 0}, {0, -12, 12, 0}, {.55, .46, .21, .48}, 0, .16, .62, .83, .4, 4},
    {"Init / Single Wave", {0, 0, 0, 0}, {0, 0, 0, 0}, {.85, 0, 0, 0}, 0, .19, .95, 0, 0, 0}};
constexpr int originalCount = sizeof(sounds) / sizeof(*sounds);
constexpr int patches = originalCount + trance::count;
inline const char *titleAt(int i) {
  return i < originalCount ? sounds[i].title : trance::library[i - originalCount].title;
}
inline Patch preset(int i) {
  if (i >= originalCount)
    return trance::make(i - originalCount);
  auto &s = sounds[i];
  bool init = i == originalCount - 1, bass = i >= 8 && i < 12, keys = i >= 16 && i < 20;
  Patch p{};
  for (int l = 0; l < 4; l++) {
    auto a = p.data() + l * Stride;
    a[Level] = s.level[l];
    a[Source] = s.src[l];
    a[Tune] = s.tune[l];
    a[Fine] = init || bass ? 0 : l == 1 ? -7 : l == 2 ? 5 : 0;
    a[Shape] = init ? 0 : .14f + .065f * ((i * 3 + l * 5) % 11);
    a[Pan] = init || bass ? 0 : l == 1 ? -.53f : l == 2 ? .55f : 0;
    a[Filter] = bass ? 4 : (!init && l == 1 && i % 3 == 0) ? 1 : 0;
    a[Cut] = sat(s.cut + .04f * l);
    a[Res] = init ? .1f : i == 12 ? .88f : bass ? .45f : .24f;
    a[Attack] = s.attack;
    a[Decay] = keys ? .37f : bass ? .15f : .27f;
    a[Hold] = keys ? .09f : s.arp ? .31f : bass ? .55f : .82f;
    a[Release] = s.release;
    a[Sweep] = init ? 0 : bass ? .38f : keys ? .21f : s.arp ? .34f : .08f;
    a[Drive] = bass ? .37f : i == 12 ? .56f : 0;
    a[Grain] = .35f + .14f * l;
  }
  p[Tone] = p[X] = p[Y] = .5f;
  p[Orbit] = init ? 0 : .84f;
  p[Motion] = s.motion;
  p[Rate] = .1f + .055f * (i % 9);
  p[Width] = init || bass ? 0 : .39f;
  p[Drift] = init || bass ? 0 : .31f;
  p[Chorus] = init || bass ? 0 : .31f;
  p[Delay] = init || bass ? 0 : s.arp ? .55f : .21f;
  p[Feedback] = .42f;
  p[Space] = s.space;
  p[Size] = .68f;
  p[Arp] = s.arp;
  p[Clock] = i == 22 ? 3 : 2;
  p[Gate] = .53f;
  p[Octaves] = 1;
  p[Gain] = .66f;
  p[Mod] = 4;
  p[Mod + 1] = 1;
  p[Mod + 2] = .34f;
  p[Mod + 3] = 5;
  p[Mod + 4] = 2;
  p[Mod + 5] = .35f;
  if (!init) {
    p[Mod + 6] = 1;
    p[Mod + 7] = i % 2 ? 1 : 2;
    p[Mod + 8] = s.motion * .29f;
  }
  return p;
}
} // namespace px
