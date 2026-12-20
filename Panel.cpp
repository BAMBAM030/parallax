#include <juce_audio_utils/juce_audio_utils.h>
#include <iostream>
#include <malloc/malloc.h>
using namespace juce;
extern AudioProcessor *JUCE_CALLTYPE createPluginFilter();
#define CHECK(x)                                                                                             \
  do {                                                                                                       \
    if (!(x)) {                                                                                              \
      std::cerr << "FAIL " << #x << " at " << __LINE__ << std::endl;                                         \
      return 1;                                                                                              \
    }                                                                                                        \
  } while (0)
static thread_local bool countNow = false;
static thread_local int allocations = 0;
extern "C" void *malloc(size_t n) {
  if (countNow)
    ++allocations;
  return malloc_zone_malloc(malloc_default_zone(), n);
}
extern "C" void *calloc(size_t n, size_t s) {
  if (countNow)
    ++allocations;
  return malloc_zone_calloc(malloc_default_zone(), n, s);
}
extern "C" void *realloc(void *ptr, size_t n) {
  if (countNow)
    ++allocations;
  return malloc_zone_realloc(ptr ? malloc_zone_from_ptr(ptr) : malloc_default_zone(), ptr, n);
}
int main(int argc, char **argv) {
  ScopedJuceInitialiser_GUI gui;
  std::unique_ptr<AudioProcessor> p(createPluginFilter());
  CHECK(p);
  p->setRateAndBufferSizeDetails(48000, 127);
  p->prepareToPlay(48000, 127);
  auto param = [&](String n) -> AudioProcessorParameter * {
    for (auto *a : p->getParameters())
      if (a->getName(80) == n)
        return a;
    return nullptr;
  };
  CHECK(param("Orbit X") && param("Arp"));
  StringArray ids;
  for (auto *a : p->getParameters()) {
    auto *r = dynamic_cast<RangedAudioParameter *>(a);
    CHECK(r && r->isAutomatable() && !ids.contains(r->paramID));
    ids.add(r->paramID);
  }
  std::cout << ids.size() << " distinct controls\n";
  auto *x = param("Orbit X");
  MemoryBlock state;
  x->setValueNotifyingHost(.23f);
  p->getStateInformation(state);
  x->setValueNotifyingHost(.76f);
  p->setStateInformation(state.getData(), 8);
  CHECK(std::abs(x->getValue() - .76) < .001);
  p->setStateInformation(state.getData(), int(state.getSize()));
  CHECK(std::abs(x->getValue() - .23) < .001);
  AudioBuffer<float> b(2, 127);
  MidiBuffer m;
  uint8 msg[300] = {0xf0};
  msg[299] = 0xf7;
  countNow = true;
  {
    MidiMessage z(msg, 300);
    CHECK(z.getRawDataSize() == 300);
  }
  countNow = false;
  CHECK(allocations > 0);
  m.addEvent(msg, 300, 0);
  m.addEvent(MidiMessage::noteOn(1, 63, .75f), 13);
  param("Arp")->setValueNotifyingHost(.25f);
  p->processBlock(b, m);
  allocations = 0;
  for (int k = 0; k < 200; k++) {
    m.clear();
    m.addEvent(msg, 300, 0);
    m.addEvent(MidiMessage::noteOn(1, 63, .75f), 13);
    m.addEvent(MidiMessage::noteOff(1, 63), 85);
    countNow = true;
    p->processBlock(b, m);
    countNow = false;
  }
  CHECK(allocations == 0);
  std::unique_ptr<AudioProcessorEditor> ed(p->createEditorIfNeeded());
  CHECK(ed && ed->getWidth() >= 800);
  auto child = [&](String id) -> Component * { return ed->findChildWithID(id); };
  auto *aTab = dynamic_cast<TextButton *>(child("tab0"));
  CHECK(aTab && aTab->getButtonText().contains("Prism WT"));
  auto *aSource = dynamic_cast<ComboBox *>(child("a_source"));
  CHECK(aSource);
  aSource->setSelectedId(8, sendNotificationSync);
  CHECK(aTab->getButtonText().contains("Granular"));
  aSource->setSelectedId(1, sendNotificationSync);
  auto slider = [&](String id) { return dynamic_cast<Slider *>(child(id)); };
  CHECK(slider("a_attack")->getTextFromValue(.25) == "251 ms");
  CHECK(slider("a_release")->getTextFromValue(.5) == "1505 ms");
  CHECK(slider("a_tune")->getTextFromValue(7) == "+7 st");
  CHECK(slider("a_fine")->getTextFromValue(-4) == "-4 ct");
  CHECK(slider("orbit_mix")->getTextFromValue(.84) == "84 %");
  CHECK(slider("rate")->getTextFromValue(.5) == "1.535 Hz");
  for (auto id :
       {"a_attack", "a_decay", "a_release", "a_grain", "rate", "a_level", "orbit_mix", "gate", "a_pan"}) {
    auto *k = slider(id);
    CHECK(k);
    for (double v : {0., .25, .5, .75, 1.})
      CHECK(std::abs(k->getValueFromText(k->getTextFromValue(v)) - v) < .005);
  }
  CHECK(slider("a_release")->getTextFromValue(.68) == "2779 ms");
  CHECK(slider("a_grain")->getTextFromValue(.63) == "139 ms");
  CHECK(slider("a_attack")->getValueFromText("0,251 s") == .25);
  CHECK(slider("a_grain")->getTooltip().contains(String::fromUTF8("Fensterlänge")));
  auto *pad = child("pad");
  CHECK(pad);
  auto ev = [&](float a, float y) {
    return MouseEvent(Desktop::getInstance().getMainMouseSource(), {a, y},
                      ModifierKeys(ModifierKeys::leftButtonModifier), 1, 0, 0, 0, 0, pad, pad,
                      Time::getCurrentTime(), {}, Time::getCurrentTime(), 1, true);
  };
  pad->mouseDown(ev(20, 40));
  pad->mouseDrag(ev(999, -40));
  pad->mouseUp(ev(999, -40));
  CHECK(x->getValue() == 1 && param("Orbit Y")->getValue() == 1);
  auto *menu = dynamic_cast<ComboBox *>(child("presets"));
  CHECK(menu && menu->getNumItems() == 57);
  CHECK(menu->getItemText(24) == "Init / Single Wave");
  StringArray names;
  for (int slot = 0; slot < 57; slot++) {
    auto title = menu->getItemText(slot);
    CHECK(menu->getItemId(slot) == slot + 1 && title.isNotEmpty() && !names.contains(title));
    if (slot >= 25)
      CHECK(title.startsWith(slot < 41 ? "Psy / " : "Goa / "));
    names.add(title);
  }
  CHECK(menu->getRootMenu()->getNumItems() == 3);
  std::vector<std::vector<float>> bankAudio;
  int reloads = 0;
  for (int i = menu->getNumItems(); i >= 1; --i) {
    menu->setSelectedId(i, sendNotificationSync);
    p->prepareToPlay(48000, 127);
    CHECK(menu->getText() == names[i - 1]);
    if (i > 25) {
      MemoryBlock saved;
      p->getStateInformation(saved);
      auto *cutoff = param("A Cutoff");
      float old = cutoff->getValue();
      cutoff->setValueNotifyingHost(.99f);
      p->setStateInformation(saved.getData(), int(saved.getSize()));
      CHECK(std::abs(cutoff->getValue() - old) < .00001f);
      MemoryBlock again;
      p->getStateInformation(again);
      CHECK(again == saved);
      ++reloads;
    }
    float peak = 0;
    std::vector<float> signal;
    for (int z = 0; z < 100; z++) {
      m.clear();
      if (z == 0)
        m.addEvent(MidiMessage::noteOn(1, 63, .9f), 5);
      p->processBlock(b, m);
      peak = std::max(peak, b.getMagnitude(0, 127));
      for (int c = 0; c < 2; c++)
        for (int k = 0; k < 127; k++) {
          float v = b.getSample(c, k);
          CHECK(std::isfinite(v) && std::abs(v) <= 1);
          signal.push_back(v);
        }
    }
    CHECK(peak > .0001f && peak <= 1);
    for (const auto &other : bankAudio)
      CHECK(other != signal);
    bankAudio.push_back(std::move(signal));
    if (argc == 2 && (i == 44 || i == 26)) {
      Image img(Image::ARGB, ed->getWidth(), ed->getHeight(), true);
      Graphics g(img);
      ed->paintEntireComponent(g, true);
      FileOutputStream out{File(argv[1]).getSiblingFile(i == 26 ? "Psy.png" : "Goa.png")};
      CHECK(out.openedOk() && out.setPosition(0) && out.truncate().wasOk() &&
            PNGImageFormat().writeImageToStream(img, out));
    }
  }
  std::cout << bankAudio.size() << " distinct renders, " << reloads << " expansion recalls OK\n";
  std::cout << menu->getNumItems() << " playable presets\n";
  if (argc == 2) {
    Image img(Image::ARGB, ed->getWidth(), ed->getHeight(), true);
    Graphics g(img);
    ed->paintEntireComponent(g, true);
    FileOutputStream stream{File(argv[1])};
    CHECK(stream.openedOk() && stream.setPosition(0) && stream.truncate().wasOk() &&
          PNGImageFormat().writeImageToStream(img, stream));
  }
  for (auto *a : p->getParameters()) {
    auto *r = dynamic_cast<RangedAudioParameter *>(a);
    auto *w = child(r->paramID);
    CHECK(w && ed->getControlParameterIndex(*w) == r->getParameterIndex());
  }
  auto tab = [&](int i) {
    auto *button = dynamic_cast<TextButton *>(child("tab" + String(i)));
    if (button)
      button->onClick();
  };
  for (int i = 0; i < 6; i++) {
    tab(i);
    for (auto *a : ed->getChildren())
      if (a->isVisible()) {
        CHECK(ed->getLocalBounds().contains(a->getBounds()));
        for (auto *b : ed->getChildren())
          if (b != a && b->isVisible())
            CHECK(!a->getBounds().intersects(b->getBounds()));
      }
    if (argc == 2 && (i == 2 || i == 4 || i == 5)) {
      Image pic(Image::ARGB, ed->getWidth(), ed->getHeight(), true);
      Graphics gg(pic);
      ed->paintEntireComponent(gg, true);
      FileOutputStream out{File(argv[1]).getSiblingFile("Page-" + String(i) + ".png")};
      CHECK(out.openedOk() && out.setPosition(0) && out.truncate().wasOk() &&
            PNGImageFormat().writeImageToStream(pic, out));
    }
    CHECK(child(i == 4   ? "route_1_from"
                : i == 5 ? "clock"
                         : String::charToString(97 + i) + "_source")
              ->isVisible());
  }
  tab(0);
  CHECK(child("a_level")->getY() == child("a_pan")->getY());
  CHECK(child("a_filter")->getY() > child("a_level")->getBottom());
  CHECK(child("a_cutoff")->getX() < child("a_attack")->getX());
  CHECK(child("a_grain")->getAlpha() < .8f);
  tab(2);
  CHECK(child("c_grain")->getAlpha() > .95f);
  tab(0);
  CHECK(child("a_attack")->getTitle().isNotEmpty());
  CHECK(dynamic_cast<Slider *>(child("a_grain"))->getTooltip().isNotEmpty());
  if (argc == 2) {
    auto file = File(argv[1]).getSiblingFile("sample-test.wav");
    CHECK(!file.exists());
    {
      FileOutputStream stream(file);
      CHECK(stream.openedOk());
      stream.write("RIFF", 4);
      stream.writeInt(36 + 8192);
      stream.write("WAVEfmt ", 8);
      stream.writeInt(16);
      stream.writeShort(1);
      stream.writeShort(1);
      stream.writeInt(48000);
      stream.writeInt(96000);
      stream.writeShort(2);
      stream.writeShort(16);
      stream.write("data", 4);
      stream.writeInt(8192);
      for (int i = 0; i < 4096; i++)
        stream.writeShort(short(19000 * std::sin(i * .042951462)));
    }
    auto *drag = dynamic_cast<FileDragAndDropTarget *>(ed.get());
    CHECK(drag);
    menu->setSelectedId(25, sendNotificationSync);
    auto render = [&]() {
      p->prepareToPlay(48000, 127);
      std::vector<float> r;
      for (int k = 0; k < 50; k++) {
        m.clear();
        if (k == 0)
          m.addEvent(MidiMessage::noteOn(1, 60, 1.f), 0);
        p->processBlock(b, m);
        r.insert(r.end(), b.getReadPointer(0), b.getReadPointer(0) + 127);
      }
      return r;
    };
    param("A Source")->setValueNotifyingHost(6.f / 7);
    auto internal = render();
    drag->filesDropped({file.getFullPathName()}, 42, 53);
    CHECK(file.deleteFile());
    auto imported = render();
    CHECK(imported != internal &&
          FloatVectorOperations::findMaximum(imported.data(), int(imported.size())) > .01f);
    MemoryBlock saved;
    p->getStateInformation(saved);
    CHECK(saved.getSize() > 16000);
    p->setStateInformation(state.getData(), int(state.getSize()));
    p->setStateInformation(saved.getData(), int(saved.getSize()));
    CHECK(imported == render());
    param("A Source")->setValueNotifyingHost(1);
    auto grains = render();
    CHECK(grains != imported &&
          FloatVectorOperations::findMaximum(grains.data(), int(grains.size())) > .001f);
    std::cout << "Import, embedded sample recall after source deletion, grains OK\n";
  }
  std::cout << "state + allocation probe + editor OK\n";
}
