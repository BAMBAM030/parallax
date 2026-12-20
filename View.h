#pragma once
namespace ui {
const Colour ink(0xff0c0f13), panel(0xff191e24), raised(0xff282f37), white(0xfff3f5f6), mid(0xffb5c1cc),
    sea(0xff76e4cf), gold(0xffeac68b), edge(0xff353c45);
const Colour hues[] = {sea, gold, Colour(0xffbeadff), Colour(0xff88caff)};
void caption(Graphics &g, String text, int x, int y, int w, int h, Colour c, float size = 13,
             bool bold = false, int align = Justification::centred) {
  g.setColour(c);
  g.setFont(Font(FontOptions(size, bold ? Font::bold : Font::plain)));
  g.drawText(text, x, y, w, h, align, true);
}
struct Readout {
  int key;
  explicit Readout(int i) : key(i < Tone ? i % Stride : i) {}
  bool pitch() const { return key == Tune || key == Fine; }
  bool timed() const {
    return key == Attack || key == Decay || key == Release || key == Grain || key == Rate;
  }
  double offset() const { return key == Rate ? .035 : key == Attack ? 1 : key == Grain ? 12 : 5; }
  double scale() const {
    return key == Rate ? 6 : key == Attack ? 4000 : key == Decay ? 1500 : key == Release ? 6000 : 320;
  }
  String format(double x) const {
    if (pitch())
      return (x > 0 ? String("+") : String()) + String(roundToInt(x)) + (key == Tune ? " st" : " ct");
    if (timed()) {
      const double t = offset() + scale() * x * x;
      return key == Rate ? String(t, 3) + " Hz" : String(roundToInt(t)) + " ms";
    }
    return (key == Gate ? String(10 + 86 * x, 1) : String(roundToInt(100 * x))) + " %";
  }
  double parse(String text, double current) const {
    if (text == format(current))
      return current;
    auto n = text.trim().replaceCharacter(',', '.');
    if (!n.containsAnyOf("0123456789"))
      return current;
    double v = n.getDoubleValue();
    if (!std::isfinite(v))
      return current;
    if (pitch())
      return v;
    if (timed()) {
      if (key != Rate && n.endsWithIgnoreCase("s") && !n.endsWithIgnoreCase("ms"))
        v *= 1000;
      return std::sqrt(std::clamp((v - offset()) / scale(), 0., 1.));
    }
    return key == Gate ? (v - 10) / 86 : v * .01;
  }
};
void surface(Graphics &g, Rectangle<float> box, float radius, Colour top, Colour bottom, Colour border) {
  g.setGradientFill(ColourGradient(top, box.getX(), box.getY(), bottom, box.getX(), box.getBottom(), false));
  g.fillRoundedRectangle(box, radius);
  g.setColour(border);
  g.drawRoundedRectangle(box.reduced(.5f), radius, 1);
}
void arrow(Graphics &g, float x, float y, float direction, Colour c) {
  Path p;
  p.startNewSubPath(x - direction * 2, y - 5);
  p.lineTo(x + direction * 3, y);
  p.lineTo(x - direction * 2, y + 5);
  g.setColour(c);
  g.strokePath(p, PathStrokeType(1.7f, PathStrokeType::curved, PathStrokeType::rounded));
}
struct Skin : LookAndFeel_V4 {
  Skin() {
    setColour(ComboBox::textColourId, white);
    setColour(PopupMenu::backgroundColourId, Colour(0xff1a2027));
    setColour(PopupMenu::highlightedBackgroundColourId, Colour(0xff34454b));
    setColour(PopupMenu::textColourId, white);
    setColour(TextButton::buttonColourId, raised);
    setColour(TextButton::textColourOffId, white);
    setColour(TextButton::textColourOnId, white);
    setColour(TooltipWindow::backgroundColourId, raised);
    setColour(TooltipWindow::textColourId, white);
    setColour(TooltipWindow::outlineColourId, edge);
  }
  Font getComboBoxFont(ComboBox &b) override {
    return Font(FontOptions(b.getComponentID() == "presets" ? 17.f : 15.f, Font::bold));
  }
  void positionComboBoxText(ComboBox &b, Label &l) override {
    l.setBounds(11, 0, b.getWidth() - 39, b.getHeight());
    l.setFont(getComboBoxFont(b));
  }
  void drawComboBox(Graphics &g, int w, int h, bool, int, int, int, int, ComboBox &b) override {
    bool active = b.isMouseOver(true) || b.hasKeyboardFocus(true);
    surface(g, b.getLocalBounds().toFloat(), 7, Colour(0xff101418), Colour(0xff161b21),
            active ? gold : Colour(0xff3c444e));
    Path p;
    p.startNewSubPath(w - 24.f, h * .5f - 2);
    p.lineTo(w - 19.f, h * .5f + 3);
    p.lineTo(w - 14.f, h * .5f - 2);
    g.setColour(active ? gold : mid);
    g.strokePath(p, PathStrokeType(1.6f, PathStrokeType::curved, PathStrokeType::rounded));
  }
  void drawButtonBackground(Graphics &g, Button &b, const Colour &, bool over, bool down) override {
    auto r = b.getLocalBounds().toFloat();
    auto id = b.getComponentID();
    bool tab = id.startsWith("tab");
    bool active = b.getToggleState();
    auto accent = tab ? b.findColour(TextButton::buttonOnColourId) : gold;
    if (b.getButtonText() == "Mutate") {
      surface(g, r, 7, down ? gold.darker() : over ? gold.brighter(.22f) : Colour(0xfff3d9aa), gold, gold);
      return;
    }
    Colour c = active ? panel.interpolatedWith(accent, .13f)
               : over ? raised.brighter(.06f)
               : tab  ? panel
                      : raised;
    if (down)
      c = c.darker(.2f);
    surface(g, r, 8, c, c.darker(.13f), active ? accent.withAlpha(.66f) : over ? mid : edge);
  }
  void drawButtonText(Graphics &g, TextButton &b, bool, bool) override {
    auto id = b.getComponentID();
    auto t = b.getButtonText();
    int w = b.getWidth(), h = b.getHeight();
    auto c = b.isEnabled() ? white : mid.withAlpha(.46f);
    if (t == "<" || t == ">") {
      arrow(g, w * .5f, h * .5f, t == "<" ? -1.f : 1.f, white);
      return;
    }
    if (id.startsWith("tab") && id.getTrailingIntValue() < 4) {
      auto accent = b.findColour(TextButton::buttonOnColourId);
      bool active = b.getToggleState();
      g.setColour(active ? accent : accent.withAlpha(.12f));
      g.fillRoundedRectangle(10, 10, 26, 26, 6);
      caption(g, t.substring(0, 1), 10, 10, 26, 26, active ? ink : accent, 16, true);
      caption(g, t.substring(1).trim(), 44, 0, w - 47, h, active ? white : mid, 14, true,
              Justification::centredLeft);
      return;
    }
    caption(g, t, 0, 0, w, h, t == "Mutate" ? ink : c, h < 32 ? 13 : 15, true);
  }
  void drawRotarySlider(Graphics &g, int x, int y, int w, int h, float v, float start, float end,
                        Slider &s) override {
    Colour c = s.findColour(Slider::rotarySliderFillColourId);
    float cx = x + w * .5f, cy = y + h * .5f, r = .5f * std::min(w, h) - 4, angle = start + v * (end - start);
    bool bipolar = s.getMinimum() < 0;
    float zero = bipolar ? (start + end) * .5f : start;
    auto arc = [&](float a, float b, Colour colour, float width) {
      if (std::abs(a - b) < .001f)
        return;
      Path path;
      path.addCentredArc(cx, cy, r, r, 0, std::min(a, b), std::max(a, b), true);
      g.setColour(colour);
      g.strokePath(path, PathStrokeType(width, PathStrokeType::curved, PathStrokeType::rounded));
    };
    arc(start, end, Colour(0xff414a53), 2.6f);
    arc(zero, angle, c.withAlpha(.13f), 6);
    arc(zero, angle, c, 2.7f);
    if (bipolar) {
      g.setColour(mid);
      g.fillRect(cx - .5f, cy - r - 3, 1.f, 6.f);
    }
    float rad = r - 5;
    g.setColour(Colours::black.withAlpha(.52f));
    g.fillEllipse(cx - rad - 1, cy - rad + 1, 2 * rad + 2, 2 * rad + 2);
    g.setGradientFill(
        ColourGradient(Colour(0xff454f58), cx, cy - rad, Colour(0xff191d23), cx, cy + rad, false));
    g.fillEllipse(cx - rad, cy - rad, 2 * rad, 2 * rad);
    g.setColour(s.isMouseOverOrDragging() ? c : Colour(0xff606a73));
    g.drawEllipse(cx - rad, cy - rad, 2 * rad, 2 * rad, .8f);
    g.setColour(white);
    g.drawLine(cx + std::sin(angle) * rad * .38f, cy - std::cos(angle) * rad * .38f,
               cx + std::sin(angle) * (rad - 2), cy - std::cos(angle) * (rad - 2), 2.2f);
  }
};
struct OrbitPad : Component {
  Synth &synth;
  bool dragging = false;
  explicit OrbitPad(Synth &s) : synth(s) {
    setComponentID("pad");
    setMouseCursor(MouseCursor::CrosshairCursor);
  }
  void paint(Graphics &g) override {
    const float w = getWidth(), h = getHeight(), x = 18 + (w - 36) * synth.value(X),
                y = 18 + (h - 36) * (1 - synth.value(Y));
    surface(g, getLocalBounds().toFloat(), 10, Colour(0xff0a131a), Colour(0xff0e141e), edge);
    g.saveState();
    g.reduceClipRegion(3, 3, getWidth() - 6, getHeight() - 6);
    g.setGradientFill(ColourGradient(sea.withAlpha(.18f), x, y, sea.withAlpha(0.f), x + 130, y + 80, true));
    g.fillAll();
    g.setColour(mid.withAlpha(.22f));
    for (int i = 1; i < 12; i++)
      for (int j = 1; j < 12; j++)
        g.fillEllipse(17 + (w - 36) * i / 12, 17 + (h - 36) * j / 12, 1.4f, 1.4f);
    float dx = x - w / 2, dy = y - h / 2;
    for (int i = 0; i < 38; i++) {
      float f = i / 37.f;
      Path ring;
      float rx = 111 - 31 * f, ry = 37 + 33 * f;
      ring.addEllipse(-rx, -ry, 2 * rx, 2 * ry);
      ring.applyTransform(
          AffineTransform::rotation(-.92f + 2.2f * f + .004f * dx)
              .translated(w * .5f + dx * (.18f + .38f * f), h * .5f + dy * (.63f - .38f * f)));
      g.setColour(hues[2].interpolatedWith(sea, f).withAlpha(.27f + .32f * f));
      g.strokePath(ring, PathStrokeType(.85f));
    }
    g.setColour(white.withAlpha(.24f));
    g.drawHorizontalLine(int(y), 18, w - 18);
    g.drawVerticalLine(int(x), 18, h - 18);
    g.restoreState();
    for (int i = 0; i < 4; i++) {
      int u = i % 2 ? int(w) - 18 : 18, v = i < 2 ? int(h) - 18 : 18;
      g.setColour(hues[i].withAlpha(.15f));
      g.fillRoundedRectangle(u - 11, v - 11, 22, 22, 6);
      caption(g, String::charToString(65 + i), u - 11, v - 11, 22, 22, hues[i], 15, true);
    }
    g.setColour(ink.withAlpha(.7f));
    g.fillEllipse(x - 11, y - 11, 22, 22);
    g.setColour(white);
    g.drawEllipse(x - 10, y - 10, 20, 20, 1.5f);
    g.setColour(sea);
    g.fillEllipse(x - 4, y - 4, 8, 8);
  }
  void mouseDown(const MouseEvent &e) override {
    if (e.mods.isPopupMenu() || dragging)
      return;
    dragging = true;
    for (int i : {X, Y})
      synth.controls[i]->beginChangeGesture();
    mouseDrag(e);
  }
  void mouseDrag(const MouseEvent &e) override {
    if (!dragging)
      return;
    synth.controls[X]->setValueNotifyingHost(sat((e.position.x - 18) / (getWidth() - 36)));
    synth.controls[Y]->setValueNotifyingHost(sat(1 - (e.position.y - 18) / (getHeight() - 36)));
    repaint();
  }
  void finish() {
    if (dragging) {
      dragging = false;
      for (int i : {X, Y})
        synth.controls[i]->endChangeGesture();
    }
  }
  void mouseUp(const MouseEvent &) override { finish(); }
  ~OrbitPad() override { finish(); }
};
template <class Base> struct Widget : Base {
  std::function<void(const MouseEvent &)> menu;
  bool popup = false;
  void mouseDown(const MouseEvent &e) override {
    popup = e.mods.isPopupMenu() || e.mods.isCtrlDown();
    if (popup)
      menu(e);
    else
      Base::mouseDown(e);
  }
  void mouseDrag(const MouseEvent &e) override {
    if (!popup)
      Base::mouseDrag(e);
  }
  void mouseUp(const MouseEvent &e) override {
    if (!popup)
      Base::mouseUp(e);
    popup = false;
  }
};
struct View final : AudioProcessorEditor, private Timer, public FileDragAndDropTarget {
  Synth &s;
  Skin skin;
  OrbitPad pad;
  TooltipWindow help{this, 620};
  ComboBox presets;
  TextButton tabs[6], previous{"<"}, next{">"}, mutate{"Mutate"}, undo{"Revert"}, open{"Load audio"},
      clear{"Clear"};
  std::unique_ptr<Widget<Slider>> knobs[Count];
  std::unique_ptr<Widget<ComboBox>> boxes[Count];
  std::unique_ptr<SliderParameterAttachment> sliders[Count];
  std::unique_ptr<ComboBoxParameterAttachment> lists[Count];
  std::unique_ptr<FileChooser> chooser;
  int page = 0, remaining = 0;
  String message;
  Patch history{};
  bool backed = false;
  explicit View(Synth &synth) : AudioProcessorEditor(synth), s(synth), pad(synth) {
    setLookAndFeel(&skin);
    addAndMakeVisible(pad);
    addAndMakeVisible(presets);
    presets.setComponentID("presets");
    auto bankMenu = [&](String label, int start, int stop) {
      PopupMenu group;
      for (int i = start; i < stop; i++)
        group.addItem(i + 1, titleAt(i));
      presets.getRootMenu()->addSubMenu(label, group);
    };
    bankMenu("Originals", 0, originalCount);
    bankMenu("Psytrance", originalCount, originalCount + trance::perGenre);
    bankMenu("Goa", originalCount + trance::perGenre, patches);
    presets.setSelectedId(s.selected + 1, dontSendNotification);
    presets.onChange = [this] {
      int n = presets.getSelectedId() - 1;
      if (n >= 0) {
        s.load(n);
        backed = false;
        undo.setEnabled(false);
        repaint();
      }
    };
    for (auto *b : {&previous, &next, &mutate, &undo, &open, &clear})
      addAndMakeVisible(b);
    previous.onClick = [this] {
      presets.setSelectedId(1 + (s.selected + patches - 1) % patches, sendNotificationSync);
    };
    next.onClick = [this] { presets.setSelectedId(1 + (s.selected + 1) % patches, sendNotificationSync); };
    mutate.setColour(TextButton::textColourOffId, gold);
    mutate.onClick = [this] {
      Random rng;
      for (int i = 0; i < Count; i++)
        history[i] = s.value(i);
      backed = true;
      undo.setEnabled(true);
      for (int l = 0; l < Tone; l += Stride)
        for (int k : {Shape, Cut, Res, Attack, Release, Grain, Drive})
          s.set(l + k, sat(history[l + k] + (rng.nextFloat() - .5f) * .38f));
      for (int k : {Drift, Width, Motion, Space, Rate, Chorus})
        s.set(k, sat(history[k] + (rng.nextFloat() - .5f) * .4f));
    };
    undo.setEnabled(false);
    undo.onClick = [this] {
      if (backed)
        for (int i = 0; i < Count; i++)
          if (history[i] != s.value(i))
            s.set(i, history[i]);
      backed = false;
      undo.setEnabled(false);
    };
    open.onClick = [this] {
      chooser = std::make_unique<FileChooser>("Load audio / max. 960000 frames", File{},
                                              "*.wav;*.aiff;*.aif;*.flac");
      chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                           [safe = Component::SafePointer<View>(this), j = page](const FileChooser &fc) {
                             if (safe && fc.getResult().existsAsFile())
                               safe->file(j, fc.getResult());
                           });
    };
    clear.onClick = [this] {
      if (page < 4) {
        {
          std::lock_guard<std::mutex> g(s.access);
          s.replaceLocked(page, {});
        }
        s.updateHostDisplay(AudioProcessor::ChangeDetails().withNonParameterStateChanged(true));
        repaint();
      }
    };
    for (int i = 0; i < 6; i++) {
      auto &t = tabs[i];
      addAndMakeVisible(t);
      t.setButtonText(i < 4 ? "Layer " + String::charToString(65 + i) : i == 4 ? "Matrix" : "Arp + FX");
      t.setComponentID("tab" + String(i));
      t.setColour(TextButton::buttonOnColourId, hues[i % 4]);
      t.onClick = [this, i] {
        pad.finish();
        page = i;
        remaining = 0;
        resized();
        repaint();
      };
    }
    for (int i = 0; i < Count; i++) {
      auto &a = *s.controls[i];
      auto popup = [this, i](const MouseEvent &e) {
        if (auto *ctx = getHostContext())
          if (auto menu = ctx->getContextMenuForParameter(s.controls[i]))
            if (menu->getEquivalentPopupMenu().getNumItems()) {
              menu->showNativeMenu(e.getEventRelativeTo(this).getPosition());
              return;
            }
        message = "Live: Configure  /  " + s.controls[i]->getName(80);
        remaining = 35;
        repaint();
      };
      if (s.options[i].isEmpty()) {
        auto &k = knobs[i];
        k = std::make_unique<Widget<Slider>>();
        k->menu = popup;
        k->setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
        k->setTextBoxStyle(Slider::TextBoxBelow, false, 78, 19);
        k->setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
        k->setColour(Slider::textBoxTextColourId, mid);
        k->setColour(Slider::rotarySliderFillColourId,
                     i < Tone ? hues[i / Stride]
                     : i == Gain || i == Space || i == Chorus || i == Delay || i == Feedback || i == Size
                         ? gold
                         : sea);
        sliders[i] = std::make_unique<SliderParameterAttachment>(a, *k);
        Readout fmt(i);
        k->setTextValueSuffix({});
        k->setScrollWheelEnabled(false);
        k->textFromValueFunction = [fmt](double v) { return fmt.format(v); };
        k->valueFromTextFunction = [fmt, knob = k.get()](const String &t) {
          return fmt.parse(t, knob->getValue());
        };
        k->updateText();
      } else {
        auto &b = boxes[i];
        b = std::make_unique<Widget<ComboBox>>();
        b->menu = popup;
        b->addItemList(s.options[i], 1);
        lists[i] = std::make_unique<ComboBoxParameterAttachment>(a, *b);
      }
      auto *w = control(i);
      w->setComponentID(a.paramID);
      addChildComponent(w);
    }
    for (int layer = 0; layer < 4; layer++) {
      auto *source = boxes[layer * Stride + Source].get();
      source->onChange = [this] {
        updateSources();
        repaint();
      };
      source->onChange();
    }
    presets.setScrollWheelEnabled(false);
    mutate.setTooltip("Variation erzeugen. Revert stellt die Werte vor der Mutation wieder her.");
    undo.setTooltip("Alle Regler auf den Stand vor der letzten Mutation setzen.");
    open.setTooltip("WAV, AIFF oder FLAC einbetten, maximal 960000 Frames.");
    clear.setTooltip("Eigenes Sample aus diesem Layer entfernen.");
    for (int i = 0; i < Count; i++) {
      auto *widget = control(i);
      widget->setTitle(s.controls[i]->getName(80));
      if (knobs[i])
        knobs[i]->setTooltip(hint(i));
      else {
        boxes[i]->setTooltip(hint(i));
        boxes[i]->setScrollWheelEnabled(false);
      }
    }
    updateSources();
    setSize(1104, 702);
    startTimerHz(12);
  }
  ~View() override {
    stopTimer();
    setLookAndFeel(nullptr);
  }
  Component *control(int i) const {
    return knobs[i] ? static_cast<Component *>(knobs[i].get()) : boxes[i].get();
  }
  int getControlParameterIndex(Component &c) override {
    for (int i = 0; i < Count; i++)
      if (control(i) == &c || control(i)->isParentOf(&c))
        return s.controls[i]->getParameterIndex();
    return -1;
  }
  void timerCallback() override {
    if (presets.getSelectedId() != s.selected + 1) {
      presets.setSelectedId(s.selected + 1, dontSendNotification);
      undo.setEnabled(false);
      backed = false;
    }
    updateSources();
    if (remaining > 0)
      --remaining;
    repaint();
  }
  bool isInterestedInFileDrag(const StringArray &f) override { return f.size() == 1 && page < 4; }
  void filesDropped(const StringArray &f, int, int) override {
    if (isInterestedInFileDrag(f))
      file(page, File(f[0]));
  }
  void file(int j, File f) {
    message = s.import(j, f) ? "Audio embedded  /  MIDI 60" : "Unsupported audio  /  max. 960000 frames";
    remaining = 48;
    repaint();
  }
  String hint(int i) const {
    switch (i < Tone ? i % Stride : i) {
    case Tune:
      return String::fromUTF8("Tonhöhe in Halbtönen");
    case Fine:
      return "Feinstimmung in Cent";
    case Shape:
      return "Wellenform, FM-Index, Sample-Start oder Grain-Position je nach Quelle.";
    case Grain:
      return String::fromUTF8("Fensterlänge in Millisekunden. Nur bei Granular aktiv.");
    case Cut:
      return String::fromUTF8("Filterbasis vor Tone, Hüllkurve und Modulation.");
    case Sweep:
      return String::fromUTF8("Wie stark die Lautstärkehüllkurve den Filter bewegt.");
    case Rate:
      return "Frequenz von LFO 1 in Hz";
    case Delay:
      return "Ping-Pong, links 1/8, rechts punktierte 1/8";
    case Width:
      return "Zweite verstimmte Stimme der Synth-Oszillatoren";
    case Orbit:
      return String::fromUTF8("0 %: feste Layer-Pegel. 100 %: Überblendung per XY-Pad.");
    case Gate:
      return String::fromUTF8("Notenlänge relativ zum Arp-Schritt");
    case Motion:
      return "LFO-Bewegung von Klangfarbe, Filter und Panorama";
    case Attack:
    case Decay:
    case Release:
      return "Zeit in ms. Eingabe auch in Sekunden, z. B. 0,5 s.";
    default:
      return s.controls[i]->getName(80);
    }
  }
  void updateSources() {
    for (int j = 0; j < 4; j++) {
      int idx = Stride * j;
      int m = int(s.value(idx + Source));
      auto name = String::charToString('A' + j) + "   " + s.options[idx + Source][m];
      if (tabs[j].getButtonText() != name)
        tabs[j].setButtonText(name);
      knobs[idx + Grain]->setAlpha(m == 7 ? 1.f : .46f);
      knobs[idx + Shape]->setAlpha(m == 5 ? .46f : 1.f);
    }
  }
  void resized() override {
    previous.setBounds(334, 20, 40, 40);
    presets.setBounds(380, 20, 352, 40);
    next.setBounds(738, 20, 40, 40);
    mutate.setBounds(880, 20, 101, 40);
    undo.setBounds(989, 20, 95, 40);
    pad.setBounds(36, 134, 268, 242);
    for (int i = 0; i < Count; i++)
      control(i)->setVisible(false);
    auto put = [&](int i, int x, int y, int w, int h) {
      control(i)->setBounds(x, y, w, h);
      control(i)->setVisible(true);
    };
    auto row = [&](int offset, std::initializer_list<int> ids, int x, int y, int pitch, int height = 80) {
      int n = 0;
      for (int i : ids)
        put(offset + i, x + pitch * n++, y, pitch - 2, height);
    };
    for (int i = 0; i < 6; i++) {
      tabs[i].setBounds(i < 4 ? 334 + i * 132 : 870 + 110 * (i - 4), 86, i < 4 ? 126 : 104, 46);
      tabs[i].setToggleState(page == i, dontSendNotification);
    }
    row(0, {X, Y, Orbit}, 37, 411, 89);
    row(0, {Tone, Motion, Rate}, 32, 580, 97);
    row(0, {Width, Drift, Vibrato}, 358, 580, 97);
    row(0, {Chorus, Delay, Space}, 684, 580, 95);
    put(Gain, 982, 576, 91, 86);
    open.setVisible(page < 4);
    clear.setVisible(page < 4);
    if (page < 4) {
      int j = page * Stride;
      put(j + Source, 351, 192, 164, 34);
      open.setBounds(351, 268, 101, 32);
      clear.setBounds(458, 268, 57, 32);
      row(j, {Shape, Grain}, 528, 208, 80);
      row(j, {Level, Pan, Tune, Fine}, 729, 213, 86);
      put(j + Filter, 557, 346, 129, 30);
      row(j, {Cut, Res, Sweep, Drive}, 347, 405, 86);
      row(j, {Attack, Decay, Hold, Release}, 729, 405, 86);
    } else if (page == 4) {
      for (int k = 0; k < 4; k++) {
        int i = Mod + 3 * k, y = 208 + 74 * k;
        put(i, 407, y, 198, 36);
        put(i + 1, 665, y, 198, 36);
        put(i + 2, 908, y - 15, 124, 66);
      }
    } else {
      put(Arp, 356, 225, 182, 37);
      put(Clock, 558, 225, 144, 37);
      put(Octaves, 722, 225, 145, 37);
      put(Gate, 919, 211, 124, 82);
      put(Feedback, 596, 393, 88, 84);
      put(Size, 979, 393, 88, 84);
    }
  }
  void paint(Graphics &g) override {
    g.fillAll(ink);
    g.setGradientFill(ColourGradient(Colour(0xff191f27), 0, 0, ink, 0, 135, false));
    g.fillRect(0, 0, getWidth(), 136);
    auto box = [&](int x, int y, int w, int h) {
      surface(g, Rectangle<int>(x, y, w, h).toFloat(), 12, Colour(0xff20262d), Colour(0xff171c22), edge);
    };
    auto head = [&](int x, int y, String str, Colour c, int width = 215) {
      caption(g, str, x, y, width, 21, c, 13, true, Justification::centredLeft);
    };
    auto thin = [&](int x, int y, int bottom) {
      g.setColour(edge);
      g.drawVerticalLine(x, float(y), float(bottom));
    };
    for (int i = 0; i < 8; i++) {
      Path a;
      a.addEllipse(-18, -8, 36, 16);
      a.applyTransform(AffineTransform::rotation(-.95f + i * .21f).translated(40, 39));
      g.setColour(sea.interpolatedWith(gold, i / 7.f));
      g.strokePath(a, PathStrokeType(1.3f));
    }
    caption(g, "PARALLAX", 73, 14, 219, 32, white, 27, true, Justification::centredLeft);
    caption(g, "A B R A C A T A B R A", 75, 44, 219, 16, gold, 11.5f, true, Justification::centredLeft);
    caption(g, String(s.selected + 1).paddedLeft('0', 2) + " / " + String(patches), 784, 20, 82, 40, mid, 14,
            true);
    box(20, 86, 300, 422);
    head(38, 100, "ORBIT", sea);
    caption(g, "Layer blend", 164, 100, 138, 21, mid, 14, false, Justification::centredRight);
    box(20, 522, 300, 152);
    box(334, 522, 312, 152);
    box(660, 522, 424, 152);
    head(38, 534, "TONE  /  MOTION", sea);
    head(352, 534, "VOICE", sea);
    head(678, 534, "EFFECTS", gold);
    thin(978, 541, 655);
    if (page < 4) {
      int j = page * Stride;
      auto c = hues[page];
      int mode = int(s.value(j + Source));
      box(334, 146, 368, 174);
      box(716, 146, 368, 174);
      box(334, 334, 368, 174);
      box(716, 334, 368, 174);
      head(352, 159, "SOURCE", c);
      head(734, 159, "LEVEL  /  PITCH", c);
      head(352, 350, "FILTER", c, 182);
      head(734, 350, "AMP ENVELOPE", c, 161);
      auto file = s.title(page);
      caption(g, file.startsWith("Internal  /") && mode < 6 ? "Drop audio here" : file, 352, 232, 164, 27,
              mid, 14, false, Justification::centredLeft);
      auto val = [&](int k) { return s.value(j + k); };
      float a = 907 + 42 * val(Attack), d = a + 12 + 30 * val(Decay), r = 1056 - 39 * val(Release),
            h = 375 - 26 * val(Hold);
      Path env;
      env.startNewSubPath(894, 375);
      env.lineTo(a, 348);
      env.quadraticTo(a + 4, h, d, h);
      env.lineTo(r, h);
      env.lineTo(1066, 375);
      g.setColour(c);
      g.strokePath(env, PathStrokeType(1.6f));
      env.closeSubPath();
      g.setColour(c.withAlpha(.12f));
      g.fillPath(env);
      for (auto pt : {Point<float>(a, 348), Point<float>(d, h), Point<float>(r, h)}) {
        g.setColour(c);
        g.fillEllipse(pt.x - 2, pt.y - 2, 4, 4);
      }
    } else if (page == 4) {
      box(334, 146, 750, 362);
      head(357, 161, "ROUTE", mid, 56);
      head(434, 161, "SOURCE", sea);
      head(674, 161, "DESTINATION", sea);
      head(943, 161, "DEPTH", sea, 120);
      for (int i = 0; i < 4; i++) {
        int y = 208 + 74 * i;
        g.setColour(edge);
        g.drawHorizontalLine(y - 18, 354, 1064);
        caption(g, "0" + String(i + 1), 350, y, 50, 36, hues[i], 16, true);
        arrow(g, 634, y + 18, 1, hues[i]);
      }
    } else {
      box(334, 146, 750, 174);
      box(334, 334, 368, 174);
      box(716, 334, 368, 174);
      head(355, 161, "ARPEGGIATOR", sea);
      caption(g, "Host tempo   /   Key retrigger", 607, 161, 450, 21, mid, 14, false,
              Justification::centredRight);
      head(354, 349, "PING-PONG DELAY", gold);
      head(736, 349, "DIFFUSE ROOM", gold);
      caption(g, "1/8  +  1/8 dotted", 355, 382, 223, 26, white, 16, true, Justification::centredLeft);
      caption(g, "Room size and decay", 736, 382, 223, 26, white, 16, true, Justification::centredLeft);
      for (int k = 0; k < 2; k++)
        for (int i = 0; i < 38; i++) {
          float u = i / 38.f, h = (k == 0 ? (i % 6 == 0 ? 52 : 2) : 12 + 35 * std::abs(std::sin(i * 4.4f))) *
                                  std::exp(-u * (k ? 2 - s.value(Size) : 3 - 2 * s.value(Feedback)));
          g.setColour(gold.withAlpha(.7f));
          g.fillRoundedRectangle(355.f + 382 * k + 5.5f * i, 473 - h, 2.7f, h, 1.f);
        }
    }
    for (int i = 0; i < Count; i++) {
      auto *w = control(i);
      if (!w->isVisible())
        continue;
      if ((i < Tone && (i % Stride == Source || i % Stride == Filter)) || i >= Mod)
        continue;
      auto r = w->getBounds();
      String label = s.labels[i];
      if (i < Tone && i % Stride == Shape) {
        int m = int(s.value(i - i % Stride + Source));
        label = m == 6 ? "Start" : m == 7 ? "Position" : m == 3 ? "FM Index" : "Shape";
      }
      if (i == Rate)
        label = "LFO Rate";
      if (i == Orbit)
        label = "Blend";
      if (i == Arp)
        label = "Direction";
      if (i == Size)
        label = "Room Size";
      caption(g, label, r.getX(), r.getY() - 21, r.getWidth(), 20,
              white.withAlpha(std::max(.55f, w->getAlpha())), 14, true);
    }
    String info = page == 4 ? "Modulation applies to all four layers. Negative depth reverses the direction."
                  : page == 5 ? "Set Delay and Space below to blend the effects."
                              : "Drag audio onto a layer page to load it.  Double-click a value to type.";
    caption(g, remaining ? message : info, 23, 676, 904, 24, remaining ? gold : mid, 12.5f, false,
            Justification::centredLeft);
    caption(g, "v1.2.0", 960, 676, 120, 24, mid, 12.5f, true, Justification::centredRight);
  }
};
} // namespace ui
AudioProcessorEditor *Synth::createEditor() { return new ui::View(*this); }
