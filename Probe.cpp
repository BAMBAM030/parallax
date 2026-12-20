#include <juce_audio_utils/juce_audio_utils.h>
#include <iostream>
using namespace juce;
#define CHECK(x)                                                                                             \
  if (!(x)) {                                                                                                \
    std::cerr << "FAIL " << #x << " at " << __LINE__ << std::endl;                                           \
    return 1;                                                                                                \
  }
int main(int argc, char **argv) {
  ScopedJuceInitialiser_GUI gui;
  CHECK(argc == 2 || argc == 4);
  AudioPluginFormatManager fm;
  auto format = std::make_unique<VST3PluginFormat>();
  auto *f = format.get();
  fm.addFormat(std::move(format));
  OwnedArray<PluginDescription> d;
  f->findAllTypesForFile(d, argv[1]);
  CHECK(d.size() == 1);
  auto &desc = *d[0];
  std::cout << desc.name << " / " << desc.manufacturerName << " " << desc.version << std::endl;
  CHECK(desc.name == "Parallax" && desc.manufacturerName == "ABRACATABRA" && desc.isInstrument);
  String error;
  auto p = fm.createPluginInstance(desc, 48000, 127, error);
  if (!p)
    std::cerr << error;
  CHECK(p && p->acceptsMidi() && p->getTotalNumOutputChannels() == 2);
  for (int rate : {44100, 48000, 96000}) {
    p->setRateAndBufferSizeDetails(rate, 127);
    p->prepareToPlay(rate, 127);
    AudioBuffer<float> b(2, 127);
    MidiBuffer m;
    float peak[2] = {};
    for (int k = 0; k < 200; k++) {
      b.clear();
      m.clear();
      if (k == 0)
        m.addEvent(MidiMessage::noteOn(1, 57, 0.92f), 43);
      if (k == 150)
        m.addEvent(MidiMessage::noteOff(1, 57), 7);
      p->processBlock(b, m);
      for (int c = 0; c < 2; c++)
        for (int i = 0; i < 127; i++) {
          float v = std::abs(b.getSample(c, i));
          CHECK(std::isfinite(v) && v <= 1 && (k != 0 || i >= 43 || v == 0));
          peak[c] = std::max(peak[c], v);
        }
    }
    std::cout << rate << " stereo peaks " << peak[0] << " " << peak[1] << std::endl;
    CHECK(peak[0] > .001 && peak[1] > .001);
    p->releaseResources();
  }
  auto param = [&](String n) -> AudioProcessorParameter * {
    for (auto *a : p->getParameters())
      if (a->getName(80) == n)
        return a;
    return nullptr;
  };
  for (auto n :
       {"Orbit X", "Orbit Y", "A Source", "B Source", "C Source", "D Source", "Arp", "Tone", "Space"}) {
    CHECK(param(n) && param(n)->isAutomatable());
  }
  auto *x = param("Orbit X");
  x->setValueNotifyingHost(.237f);
  MemoryBlock data;
  p->getStateInformation(data);
  CHECK(data.getSize() > 64);
  x->setValueNotifyingHost(.7f);
  p->setStateInformation(data.getData(), (int)data.getSize());
  CHECK(std::abs(x->getValue() - .237f) < .001f);
  if (argc == 4) {
    const bool reference = String(argv[2]) == "record";
    CHECK(reference || String(argv[2]) == "compare");
    File dir(argv[3]);
    CHECK(dir.isDirectory());
    auto audioFile = dir.getChildFile("render.bin"), stateFile = dir.getChildFile("legacy.bin"),
         idsFile = dir.getChildFile("controls.txt");
    if (reference) {
      CHECK(!audioFile.exists() && !stateFile.exists() && !idsFile.exists());
    }
    StringArray ids;
    for (auto *a : p->getParameters()) {
      auto *h = dynamic_cast<HostedAudioProcessorParameter *>(a);
      CHECK(h);
      ids.add(h->getParameterID() + " " + a->getName(80) + " " + String(int(a->isAutomatable())));
      if (a->getName(80) == "Route 4 Depth")
        break;
    }
    CHECK(ids.size() == 95);
    for (auto id : ids)
      CHECK(id.endsWith(" 1"));
    if (reference) {
      CHECK(idsFile.replaceWithText(ids.joinIntoString("\n"), false, false, "\n"));
      CHECK(stateFile.replaceWithData(data.getData(), data.getSize()));
    } else {
      CHECK(idsFile.loadFileAsString() == ids.joinIntoString("\n"));
      MemoryBlock legacy;
      CHECK(stateFile.loadFileAsData(legacy));
      x->setValueNotifyingHost(.84f);
      p->setStateInformation(legacy.getData(), int(legacy.getSize()));
      CHECK(std::abs(x->getValue() - .237f) < .001f);
    }
    MemoryOutputStream renders;
    int cases = 0;
    for (int rate : {44100, 48000, 96000})
      for (int n : {63, 127})
        for (int mode = 0; mode < 8; mode++) {
          param("A Source")->setValueNotifyingHost(mode / 7.f);
          param("Arp")->setValueNotifyingHost(mode == 7 ? .25f : 0.f);
          p->setRateAndBufferSizeDetails(rate, n);
          p->prepareToPlay(rate, n);
          AudioBuffer<float> b(2, n);
          MidiBuffer m;
          float peak = 0;
          for (int k = 0; k < 190; k++) {
            b.clear();
            m.clear();
            if (k == 0)
              m.addEvent(MidiMessage::noteOn(1, 57, .49f), 19);
            if (k == 35)
              m.addEvent(MidiMessage::noteOn(1, 64, .99f), 8);
            if (k == 61)
              m.addEvent(MidiMessage::noteOff(1, 57), 6);
            if (k == 117)
              m.addEvent(MidiMessage::noteOff(1, 64), 12);
            p->processBlock(b, m);
            peak = std::max(peak, b.getMagnitude(0, n));
            for (int ch = 0; ch < 2; ch++)
              renders.write(b.getReadPointer(ch), sizeof(float) * n);
          }
          CHECK(peak > .0001f);
          p->releaseResources();
          ++cases;
        }
    if (reference) {
      CHECK(audioFile.replaceWithData(renders.getData(), renders.getDataSize()));
    } else {
      MemoryBlock old;
      CHECK(audioFile.loadFileAsData(old) && old.getSize() == renders.getDataSize());
      MemoryInputStream a(old, false), b(renders.getData(), renders.getDataSize(), false);
      float delta = 0;
      while (!a.isExhausted()) {
        float diff = std::abs(a.readFloat() - b.readFloat());
        CHECK(std::isfinite(diff));
        delta = std::max(diff, delta);
      }
      std::cout << "max sample delta: " << delta << std::endl;
      CHECK(delta == 0);
    }
    std::cout << cases << " stereo cases, " << ids.size() << " automation IDs, " << argv[2] << " OK\n";
  }
  std::unique_ptr<AudioProcessorEditor> e(p->createEditorIfNeeded());
  CHECK(e && e->getWidth() >= 800);
  std::cout << "State + native editor OK\n";
}
