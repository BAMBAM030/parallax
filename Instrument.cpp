#include <juce_audio_utils/juce_audio_utils.h>
#include "Bank.h"
#include <mutex>
using namespace juce;
using namespace px;
struct Recording : px::Audio {
  String title;
};
struct Synth final : AudioProcessor {
  RangedAudioParameter *controls[Count]{};
  String labels[Count];
  StringArray options[Count];
  Core core;
  std::atomic<int> selected{0};
  std::mutex access;
  using Clip = std::unique_ptr<Recording>;
  std::array<Clip, 4> clips;
  std::vector<Clip> retired;
  std::atomic<Recording *> ptr[4]{};
  std::atomic<int> readers{0};
  Synth() : AudioProcessor(BusesProperties().withOutput("Stereo", AudioChannelSet::stereo(), true)) {
    auto initial = preset(0);
    auto add = [&](int i, String label, float lo = 0, float hi = 1, float step = 0,
                   StringArray choices = {}) {
      labels[i] = label;
      options[i] = choices;
      String prefix = i < Tone   ? String::charToString(65 + i / Stride) + " "
                      : i >= Mod ? "Route " + String(1 + (i - Mod) / 3) + " "
                                 : "";
      String name = prefix + label;
      ParameterID id{name.toLowerCase().replaceCharacter(' ', '_'), 1};
      if (choices.isEmpty())
        controls[i] = new AudioParameterFloat(id, name, NormalisableRange<float>(lo, hi, step), initial[i]);
      else
        controls[i] = new AudioParameterChoice(id, name, choices, int(initial[i]));
      addParameter(controls[i]);
    };
    auto list = [&](int i, String n, StringArray ch) { add(i, n, 0, 1, 0, ch); };
    for (int j = 0; j < Tone; j += Stride) {
      add(j + Level, "Level");
      list(j + Source, "Source",
           {"Prism WT", "Hollow WT", "Alloy WT", "Phase FM", "Ring", "Noise", "Sample", "Granular"});
      add(j + Shape, "Shape");
      add(j + Tune, "Tune", -24, 24, 1);
      add(j + Fine, "Fine", -50, 50, 1);
      add(j + Pan, "Pan", -1, 1);
      add(j + Cut, "Cutoff");
      add(j + Res, "Resonance");
      list(j + Filter, "Filter", {"Low 12", "Band", "High", "Notch", "Low 24"});
      add(j + Attack, "Attack");
      add(j + Decay, "Decay");
      add(j + Hold, "Sustain");
      add(j + Release, "Release");
      add(j + Sweep, "Env Depth", -1, 1);
      add(j + Drive, "Drive");
      add(j + Grain, "Grain");
    }
    add(Tone, "Tone");
    add(X, "Orbit X");
    add(Y, "Orbit Y");
    add(Orbit, "Orbit Mix");
    add(Motion, "Motion");
    add(Rate, "Rate");
    add(Width, "Unison");
    add(Drift, "Drift");
    add(Vibrato, "Vibrato");
    add(Chorus, "Chorus");
    add(Delay, "Delay");
    add(Feedback, "Feedback");
    add(Space, "Space");
    add(Size, "Size");
    list(Arp, "Arp", {"Off", "Up", "Down", "Bounce", "Random"});
    list(Clock, "Clock", {"1/4", "1/8", "1/16", "1/8 T", "1/32"});
    add(Gate, "Gate");
    list(Octaves, "Range", {"1 oct", "2 oct", "3 oct"});
    add(Gain, "Output");
    for (int m = Mod; m < Count; m += 3) {
      list(m, "From",
           {"Off", "LFO 1", "LFO 2", "Velocity", "Wheel", "Pressure", "Orbit X", "Orbit Y", "Amp env"});
      list(m + 1, "To", {"Off", "Cutoff", "Shape", "Pitch", "Pan", "Level"});
      add(m + 2, "Depth", -1, 1);
    }
  }
  const String getName() const override { return "Parallax"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  bool isMidiEffect() const override { return false; }
  bool isBusesLayoutSupported(const BusesLayout &l) const override {
    return l.getMainOutputChannelSet() == AudioChannelSet::stereo() &&
           l.getMainInputChannelSet().isDisabled();
  }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const String getProgramName(int) override { return {}; }
  void changeProgramName(int, const String &) override {}
  double getTailLengthSeconds() const override { return 16; }
  void prepareToPlay(double sr, int) override { core.prepare(sr); }
  void releaseResources() override {}
  void reset() override {
    if (getSampleRate() > 0)
      core.prepare(getSampleRate());
  }
  float value(int i) const { return controls[i]->convertFrom0to1(controls[i]->getValue()); }
  void set(int i, float v) {
    auto &a = *controls[i];
    a.beginChangeGesture();
    a.setValueNotifyingHost(a.convertTo0to1(v));
    a.endChangeGesture();
  }
  void load(int n) {
    auto d = preset(n);
    for (int i = 0; i < Count; i++)
      set(i, d[i]);
    selected = n;
  }
  void processBlock(AudioBuffer<float> &b, MidiBuffer &midi) override {
    ScopedNoDenormals quiet;
    b.clear();
    if (b.getNumChannels() < 2)
      return;
    Patch data;
    for (int i = 0; i < Count; i++)
      data[i] = value(i);
    double tempo = 120;
    if (auto *h = getPlayHead())
      if (auto pos = h->getPosition())
        if (auto bpm = pos->getBpm())
          if (std::isfinite(*bpm))
            tempo = *bpm;
    core.update(data, tempo);
    ++readers;
    for (int i = 0; i < 4; i++)
      core.sample[i] = ptr[i].load();
    auto *l = b.getWritePointer(0);
    auto *r = b.getWritePointer(1);
    int k = 0;
    auto render = [&](int end) {
      while (k < end) {
        auto y = core.next();
        l[k] = y[0];
        r[k] = y[1];
        ++k;
      }
    };
    for (auto msg : midi) {
      if (msg.numBytes < 2 || msg.numBytes > 3)
        continue;
      render(std::min(b.getNumSamples(), msg.samplePosition));
      auto *d = msg.data;
      core.midi(d[0], d[1] & 127, msg.numBytes == 3 ? d[2] & 127 : 0);
    }
    render(b.getNumSamples());
    --readers;
    midi.clear();
  }
  void replaceLocked(int j, Clip wav) {
    ptr[j].store(wav.get());
    if (clips[j])
      retired.push_back(std::move(clips[j]));
    clips[j] = std::move(wav);
    if (!readers.load())
      retired.clear();
  }
  String title(int j) {
    std::lock_guard<std::mutex> guard(access);
    return clips[j] ? clips[j]->title : "Internal  /  Glass " + String(j + 1);
  }
  static constexpr int limit = 960000;
  bool import(int j, File file) {
    AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<AudioFormatReader> reader(fm.createReaderFor(file));
    if (!reader || reader->lengthInSamples < 32 || reader->lengthInSamples > limit ||
        !(reader->sampleRate >= 8000 && reader->sampleRate <= 192000) || reader->numChannels < 1 ||
        reader->numChannels > 2)
      return false;
    int n = int(reader->lengthInSamples);
    AudioBuffer<float> tmp(int(reader->numChannels), n);
    if (!reader->read(&tmp, 0, n, 0, true, true))
      return false;
    auto w = std::make_unique<Recording>();
    w->title = file.getFileName();
    w->rate = reader->sampleRate;
    w->mono.resize(n);
    for (int i = 0; i < n; i++) {
      float v = tmp.getSample(0, i);
      if (tmp.getNumChannels() > 1)
        v = .5f * (v + tmp.getSample(1, i));
      if (!std::isfinite(v))
        return false;
      w->mono[i] = std::clamp(v, -1.f, 1.f);
    }
    {
      std::lock_guard<std::mutex> guard(access);
      replaceLocked(j, std::move(w));
    }
    if (value(j * Stride + Source) != 7)
      set(j * Stride + Source, 6);
    updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
    return true;
  }
  void getStateInformation(MemoryBlock &b) override {
    MemoryOutputStream out(b, false);
    out.writeInt(0x50584c31);
    out.writeInt(selected.load());
    for (auto *a : controls)
      out.writeFloat(a->getValue());
    std::lock_guard<std::mutex> guard(access);
    for (auto &w : clips) {
      if (!w) {
        out.writeInt(0);
        continue;
      }
      out.writeInt(int(w->mono.size()));
      out.writeDouble(w->rate);
      auto len = w->title.getNumBytesAsUTF8();
      out.writeInt(int(len));
      out.write(w->title.toRawUTF8(), len);
      out.write(w->mono.data(), w->mono.size() * sizeof(float));
    }
  }
  void setStateInformation(const void *data, int bytes) override {
    if (!data || bytes < int(8 + 4 * Count + 16))
      return;
    MemoryInputStream in(data, size_t(bytes), false);
    if (in.readInt() != 0x50584c31)
      return;
    int n = in.readInt();
    if (n < 0 || n >= patches)
      return;
    Patch p;
    for (auto &v : p) {
      v = in.readFloat();
      if (!(v >= 0 && v <= 1))
        return;
    }
    std::array<Clip, 4> temp;
    for (auto &w : temp) {
      if (in.getNumBytesRemaining() < 4)
        return;
      int len = in.readInt();
      if (!len)
        continue;
      if (len < 32 || len > limit)
        return;
      double rate = in.readDouble();
      int chars = in.readInt();
      if (!(rate >= 8000 && rate <= 192000) || chars < 1 || chars > 2048 ||
          in.getNumBytesRemaining() < chars + 4 * len)
        return;
      w = std::make_unique<Recording>();
      w->rate = rate;
      char name[2049]{};
      in.read(name, chars);
      if (!CharPointer_UTF8::isValidString(name, chars))
        return;
      w->title = String::fromUTF8(name, chars);
      w->mono.resize(len);
      in.read(w->mono.data(), 4 * len);
      for (float v : w->mono)
        if (!(v >= -1 && v <= 1))
          return;
    }
    if (!in.isExhausted())
      return;
    {
      std::lock_guard<std::mutex> guard(access);
      for (int j = 0; j < 4; j++)
        replaceLocked(j, std::move(temp[j]));
    }
    selected = n;
    for (int i = 0; i < Count; i++)
      controls[i]->setValueNotifyingHost(p[i]);
  }
  bool hasEditor() const override { return true; }
  AudioProcessorEditor *createEditor() override;
};
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new Synth; }
#include "View.h"
