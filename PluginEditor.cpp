// AI VOICE PRO - Interface gráfica
#include "PluginEditor.h"

using namespace juce;

namespace
{
    constexpr int kW = 1080, kH = 690;

    Font uiFont (float h, bool bold = false)
    {
        return Font (FontOptions (h, bold ? Font::bold : Font::plain));
    }
}

//==============================================================================
// LookAndFeel
AIVoiceLookAndFeel::AIVoiceLookAndFeel()
{
    setColour (ComboBox::backgroundColourId, Theme::panel);
    setColour (ComboBox::textColourId, Theme::text);
    setColour (ComboBox::outlineColourId, Theme::edge);
    setColour (ComboBox::arrowColourId, Theme::cyan);
    setColour (PopupMenu::backgroundColourId, Theme::bg1);
    setColour (PopupMenu::textColourId, Theme::text);
    setColour (PopupMenu::highlightedBackgroundColourId, Theme::cyan.withAlpha (0.18f));
    setColour (PopupMenu::highlightedTextColourId, Theme::cyan);
    setColour (PopupMenu::headerTextColourId, Theme::dim);
    setColour (Label::textColourId, Theme::text);
    setColour (Slider::textBoxTextColourId, Theme::text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (TextEditor::backgroundColourId, Theme::panel);
    setColour (TextEditor::textColourId, Theme::text);
    setColour (TextEditor::highlightColourId, Theme::cyan.withAlpha (0.3f));
    setColour (CaretComponent::caretColourId, Theme::cyan);
    setColour (TextButton::textColourOffId, Theme::text);
    setColour (TextButton::textColourOnId, Theme::bg0);
}

void AIVoiceLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                           float a0, float a1, Slider& s)
{
    const bool big = s.getProperties().getWithDefault ("big", false);
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (big ? 6.0f : 4.0f);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    const float track = big ? 7.0f : 4.5f;
    const float ringR = r - track;

    // trilha
    Path bgArc; bgArc.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, a0, a1, true);
    g.setColour (Theme::edge.brighter (0.1f));
    g.strokePath (bgArc, PathStrokeType (track, PathStrokeType::curved, PathStrokeType::rounded));

    // valor (com brilho)
    if (pos > 0.001f)
    {
        Path v; v.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, a0, ang, true);
        ColourGradient grad (Theme::cyan, c.x - r, c.y + r, Theme::violet, c.x + r, c.y - r, false);
        g.setGradientFill (grad);
        g.setOpacity (0.22f);
        g.strokePath (v, PathStrokeType (track * 2.6f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setOpacity (1.0f);
        g.strokePath (v, PathStrokeType (track, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // corpo do knob
    const float kr = ringR - track * (big ? 1.6f : 1.4f);
    {
        ColourGradient body (Colour (0xff2a3242), c.x - kr * 0.6f, c.y - kr * 0.8f, Colour (0xff0b0e14), c.x + kr * 0.5f, c.y + kr, true);
        g.setGradientFill (body);
        g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
        g.setColour (Colours::black.withAlpha (0.6f));
        g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 1.5f);
        g.setColour (Colours::white.withAlpha (0.06f));
        g.drawEllipse (c.x - kr + 1.5f, c.y - kr + 1.5f, kr * 2 - 3, kr * 2 - 3, 1.0f);
    }
    if (big)
    {
        // anel interno luminoso
        g.setColour (Theme::cyan.withAlpha (0.10f + 0.25f * pos));
        g.drawEllipse (c.x - kr * 0.72f, c.y - kr * 0.72f, kr * 1.44f, kr * 1.44f, 1.2f);
    }

    // ponteiro
    const float p0 = kr * 0.35f, p1 = kr * 0.86f;
    const Point<float> d (std::sin (ang), -std::cos (ang));
    g.setColour (Theme::cyan.withAlpha (0.35f));
    g.drawLine (c.x + d.x * p0, c.y + d.y * p0, c.x + d.x * p1, c.y + d.y * p1, big ? 6.0f : 4.5f);
    g.setColour (Colours::white);
    g.drawLine (c.x + d.x * p0, c.y + d.y * p0, c.x + d.x * p1, c.y + d.y * p1, big ? 2.5f : 2.0f);
}

void AIVoiceLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    const bool isBypass = b.getButtonText() == "BYPASS";
    const Colour accent = isBypass ? Theme::red : Theme::cyan;

    g.setColour (on ? accent.withAlpha (0.85f) : Theme::panel.brighter (over ? 0.12f : 0.0f).darker (down ? 0.2f : 0.0f));
    g.fillRoundedRectangle (r, 5.0f);
    if (on)
    {
        g.setColour (accent.withAlpha (0.35f));
        g.drawRoundedRectangle (r.expanded (1.5f), 6.0f, 2.0f);
    }
    g.setColour (on ? accent : Theme::edge.brighter (over ? 0.3f : 0.0f));
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
}

void AIVoiceLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setFont (uiFont (13.0f, true));
    g.setColour (b.getToggleState() ? Theme::bg0 : Theme::text);
    g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred);
}

void AIVoiceLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (Theme::panel);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (box.hasKeyboardFocus (true) ? Theme::cyan : Theme::edge);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    Path arrow;
    const float ax = (float) w - 18.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 5, ay - 2.5f, ax + 5, ay - 2.5f, ax, ay + 3.5f);
    g.setColour (Theme::cyan);
    g.fillPath (arrow);
}

Font AIVoiceLookAndFeel::getComboBoxFont (ComboBox&) { return uiFont (14.0f, true); }
Font AIVoiceLookAndFeel::getPopupMenuFont()          { return uiFont (14.0f); }

void AIVoiceLookAndFeel::drawPopupMenuBackground (Graphics& g, int w, int h)
{
    g.fillAll (Theme::bg1);
    g.setColour (Theme::edge);
    g.drawRect (0, 0, w, h);
}

Label* AIVoiceLookAndFeel::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (uiFont (13.0f, true));
    l->setColour (Label::textColourId, Theme::text);
    l->setColour (Label::backgroundColourId, Colours::transparentBlack);
    l->setColour (Label::outlineColourId, Colours::transparentBlack);
    l->setJustificationType (Justification::centred);
    return l;
}

void AIVoiceLookAndFeel::drawLabel (Graphics& g, Label& l)
{
    if (dynamic_cast<Slider*> (l.getParentComponent()) != nullptr)
    {
        auto r = l.getLocalBounds().toFloat().reduced (8.0f, 1.0f);
        g.setColour (Theme::bg0.withAlpha (0.75f));
        g.fillRoundedRectangle (r, 9.0f);
        g.setColour (Theme::edge);
        g.drawRoundedRectangle (r, 9.0f, 1.0f);
        if (! l.isBeingEdited())
        {
            g.setColour (Theme::text);
            g.setFont (uiFont (12.5f, true));
            g.drawText (l.getText(), l.getLocalBounds(), Justification::centred);
        }
        return;
    }
    LookAndFeel_V4::drawLabel (g, l);
}

//==============================================================================
// Espectro
SpectrumView::SpectrumView (AIVoiceProProcessor& p) : proc (p) { setOpaque (false); }

float SpectrumView::xToFreq (float x) const
{
    const float w = (float) jmax (1, getWidth());
    return 20.0f * std::pow (1000.0f, x / w);     // 20 Hz .. 20 kHz
}

void SpectrumView::analyse (const std::array<float, AIVoiceProProcessor::kSpecSize>& src, int wp, std::vector<float>& dest)
{
    std::fill (work.begin(), work.end(), 0.0f);
    int start = wp - kSize; if (start < 0) start += AIVoiceProProcessor::kSpecSize;
    for (int i = 0; i < kSize; ++i)
        work[(size_t) i] = src[(size_t) ((start + i) % AIVoiceProProcessor::kSpecSize)];
    window.multiplyWithWindowingTable (work.data(), (size_t) kSize);
    fft.performFrequencyOnlyForwardTransform (work.data());

    const int W = getWidth();
    if ((int) dest.size() != W) dest.assign ((size_t) W, -100.0f);
    const double sr = proc.currentSampleRate.load();
    for (int x = 0; x < W; ++x)
    {
        const float f0 = xToFreq ((float) x), f1 = xToFreq ((float) x + 1.0f);
        int b0 = (int) (f0 / sr * kSize), b1 = (int) (f1 / sr * kSize);
        b0 = jlimit (1, kSize / 2 - 1, b0); b1 = jlimit (b0, kSize / 2 - 1, b1);
        float mag = 0.0f;
        for (int b = b0; b <= b1; ++b) mag = jmax (mag, work[(size_t) b]);
        float db = Decibels::gainToDecibels (mag / (float) kSize * 4.0f, -120.0f);
        db += 4.5f * std::log2 (jmax (20.0f, f0) / 1000.0f);   // inclinação de 4.5 dB/oit (leitura musical)
        float& s = dest[(size_t) x];
        s = db > s ? s + (db - s) * 0.6f : s + (db - s) * 0.18f;
    }
}

void SpectrumView::update()
{
    const int wp = proc.specWritePos.load (std::memory_order_acquire);
    analyse (proc.specIn, wp, smIn);
    analyse (proc.specOut, wp, smOut);
    repaint();
}

void SpectrumView::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Theme::bg0.withAlpha (0.9f));
    g.fillRoundedRectangle (r, 8.0f);

    const float minDb = -96.0f, maxDb = 0.0f;
    auto yOf = [&] (float db) { return r.getBottom() - (jlimit (minDb, maxDb, db) - minDb) / (maxDb - minDb) * r.getHeight(); };

    // grade
    g.setFont (uiFont (10.0f));
    for (float f : { 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f })
    {
        const float x = r.getWidth() * std::log (f / 20.0f) / std::log (1000.0f);
        g.setColour (Theme::edge.withAlpha (0.55f));
        g.drawVerticalLine ((int) x, r.getY(), r.getBottom());
        g.setColour (Theme::dim);
        g.drawText (f >= 1000 ? String (f / 1000.0f, 0) + "k" : String ((int) f), (int) x + 3, (int) r.getBottom() - 14, 40, 12, Justification::left);
    }
    for (float db = -84.0f; db < 0.0f; db += 12.0f)
    {
        g.setColour (Theme::edge.withAlpha (0.35f));
        g.drawHorizontalLine ((int) yOf (db), r.getX(), r.getRight());
    }

    auto makePath = [&] (const std::vector<float>& v, bool closed)
    {
        Path p;
        if (v.empty()) return p;
        p.startNewSubPath (0, yOf (v[0]));
        for (size_t x = 1; x < v.size(); ++x) p.lineTo ((float) x, yOf (v[x]));
        if (closed) { p.lineTo (r.getRight(), r.getBottom()); p.lineTo (0, r.getBottom()); p.closeSubPath(); }
        return p;
    };

    g.saveState();
    g.reduceClipRegion (getLocalBounds().reduced (1));
    // entrada: linha discreta
    g.setColour (Theme::dim.withAlpha (0.55f));
    g.strokePath (makePath (smIn, false), PathStrokeType (1.0f));
    // saída: preenchimento em gradiente + contorno luminoso
    auto out = makePath (smOut, true);
    ColourGradient fill (Theme::cyan.withAlpha (0.28f), 0, r.getY(), Theme::violet.withAlpha (0.02f), 0, r.getBottom(), false);
    g.setGradientFill (fill);
    g.fillPath (out);
    auto line = makePath (smOut, false);
    g.setColour (Theme::cyan.withAlpha (0.25f));
    g.strokePath (line, PathStrokeType (4.0f));
    g.setColour (Theme::cyan);
    g.strokePath (line, PathStrokeType (1.4f));
    g.restoreState();

    g.setColour (Theme::dim);
    g.setFont (uiFont (11.0f, true));
    g.drawText ("SPECTRUM", r.reduced (10, 6), Justification::topLeft);
    g.setColour (Theme::dim.withAlpha (0.8f));
    g.drawText ("IN", r.reduced (10, 6).withTrimmedLeft (r.getWidth() - 90), Justification::topLeft);
    g.setColour (Theme::cyan);
    g.drawText ("OUT", r.reduced (10, 6).withTrimmedLeft (r.getWidth() - 60), Justification::topLeft);

    g.setColour (Theme::edge);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
}

//==============================================================================
// Medidores
void LevelMeter::setValue (float db)
{
    if (kind == Kind::level)
    {
        value = db > value ? db : value - 1.2f;           // queda ~36 dB/s
        if (db > peak) { peak = db; peakHoldFrames = 45; }
        else if (--peakHoldFrames < 0) peak -= 0.8f;
    }
    else
    {
        value = db > value ? db : value + (db - value) * 0.15f;
    }
    repaint();
}

void LevelMeter::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    auto bar = r.withTrimmedBottom (20).withTrimmedTop (4);
    g.setColour (Theme::bg0);
    g.fillRoundedRectangle (bar, 4.0f);

    if (kind == Kind::level)
    {
        auto norm = [] (float db) { return jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f); };
        const float v = norm (value);
        auto fillR = bar.reduced (3).withTop (bar.reduced (3).getBottom() - bar.reduced (3).getHeight() * v);
        ColourGradient grad (Theme::green, 0, bar.getBottom(), Theme::red, 0, bar.getY(), false);
        grad.addColour (0.70, Theme::cyan);
        grad.addColour (0.88, Theme::amber);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (fillR, 2.0f);
        const float py = bar.reduced (3).getBottom() - bar.reduced (3).getHeight() * norm (peak);
        g.setColour (peak > -1.0f ? Theme::red : Colours::white);
        g.fillRect (bar.getX() + 3, py - 1, bar.getWidth() - 6, 2.0f);
        // escala
        g.setColour (Theme::edge.brighter (0.2f));
        for (float db : { -6.f, -12.f, -24.f, -36.f, -48.f })
            g.drawHorizontalLine ((int) (bar.reduced (3).getBottom() - bar.reduced (3).getHeight() * norm (db)), bar.getX(), bar.getX() + 4);
    }
    else
    {
        const float v = jlimit (0.0f, 1.0f, value / 18.0f);
        auto fillR = bar.reduced (3).withHeight (bar.reduced (3).getHeight() * v);
        ColourGradient grad (Theme::amber, 0, bar.getY(), Theme::red, 0, bar.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (fillR, 2.0f);
    }
    g.setColour (Theme::edge);
    g.drawRoundedRectangle (bar, 4.0f, 1.0f);

    g.setColour (Theme::dim);
    g.setFont (uiFont (10.5f, true));
    String txt = kind == Kind::level ? (peak < -90 ? String ("-inf") : String (peak, 1)) : String (value, 1);
    g.drawText (name, r.removeFromBottom (20).withTrimmedTop (2).toNearestInt(), Justification::centred);
    g.setColour (Theme::text);
    g.setFont (uiFont (9.5f));
    g.drawText (txt, bar.withHeight (14).translated (0, 2).toNearestInt(), Justification::centred);
}

//==============================================================================
void ModuleChip::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const float a = jlimit (0.0f, 1.0f, act);
    const Colour c = on ? Theme::cyan : Theme::dim;
    g.setColour (on ? Theme::cyan.withAlpha (0.06f + 0.22f * a) : Theme::panel);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (on ? Theme::cyan.withAlpha (0.35f + 0.5f * a) : Theme::edge);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    // LED
    const float led = 6.0f;
    auto lr = Rectangle<float> (r.getX() + 8, r.getCentreY() - led / 2, led, led);
    if (on)
    {
        g.setColour (Theme::cyan.withAlpha (0.25f + 0.5f * a));
        g.fillEllipse (lr.expanded (2.5f));
    }
    g.setColour (on ? Theme::cyan.interpolatedWith (Colours::white, a * 0.6f) : Theme::edge.brighter (0.3f));
    g.fillEllipse (lr);
    g.setColour (on ? Theme::text : c);
    g.setFont (uiFont (10.5f, true));
    g.drawText (title, r.withTrimmedLeft (18).toNearestInt(), Justification::centred);
}

//==============================================================================
KnobWithLabel::KnobWithLabel (AudioProcessorValueTreeState& s, const String& id, const String& t, bool big)
    : title (t), isBig (big)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 90, 20);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.22f, MathConstants<float>::pi * 2.78f, true);
    slider.setMouseDragSensitivity (big ? 320 : 260);
    slider.setVelocityBasedMode (false);
    slider.getProperties().set ("big", big);
    slider.setPopupDisplayEnabled (false, false, nullptr);
    addAndMakeVisible (slider);
    att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
    slider.setDoubleClickReturnValue (true, s.getParameter (id)->convertFrom0to1 (s.getParameter (id)->getDefaultValue()));
}

void KnobWithLabel::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (isBig ? 26 : 20);
    slider.setBounds (r);
}

void KnobWithLabel::paint (Graphics& g)
{
    g.setColour (isBig ? Theme::cyan : Theme::text.withAlpha (0.85f));
    g.setFont (uiFont (isBig ? 15.0f : 12.0f, true));
    g.drawText (title, getLocalBounds().removeFromTop (isBig ? 24 : 18), Justification::centred);
}

//==============================================================================
// Editor
AIVoiceProEditor::AIVoiceProEditor (AIVoiceProProcessor& p)
    : AudioProcessorEditor (&p), proc (p), spectrum (p)
{
    setLookAndFeel (&lnf);

    addAndMakeVisible (spectrum);
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    addAndMakeVisible (grMeter);

    amountKnob = std::make_unique<KnobWithLabel> (p.apvts, ParamIDs::amount, "AI VOICE AMOUNT", true);
    outputKnob = std::make_unique<KnobWithLabel> (p.apvts, ParamIDs::output, "OUTPUT");
    addAndMakeVisible (*amountKnob);
    addAndMakeVisible (*outputKnob);

    const std::pair<const char*, const char*> defs[] = {
        { ParamIDs::character, "AI CHARACTER" }, { ParamIDs::metallic, "METALLIC" }, { ParamIDs::warmth, "WARMTH" },
        { ParamIDs::clarity, "CLARITY" }, { ParamIDs::presence, "PRESENCE" }, { ParamIDs::smooth, "SMOOTH" },
        { ParamIDs::depth, "DEPTH" }, { ParamIDs::deesser, "DE-ESSER" }, { ParamIDs::compression, "COMPRESSION" } };
    for (auto& d : defs)
    {
        knobs.push_back (std::make_unique<KnobWithLabel> (p.apvts, d.first, d.second));
        addAndMakeVisible (*knobs.back());
    }

    for (auto* t : { "HPF", "CLEAN", "LEVEL", "EQ", "DYN EQ", "RESO", "DE-ESS", "HARMONIC", "MULTIBAND", "DENSITY", "LIMITER" })
        addAndMakeVisible (chips.add (new ModuleChip (t)));

    // presets
    addAndMakeVisible (presetBox);
    presetBox.setJustificationType (Justification::centred);
    presetBox.onChange = [this] { presetChosen(); };
    refreshPresetList();

    addAndMakeVisible (saveButton);
    saveButton.onClick = [this]
    {
        chooser = std::make_unique<FileChooser> ("Salvar preset AI VOICE PRO",
                                                 AIVoiceProProcessor::getUserPresetFolder().getChildFile ("Meu preset.aivp"), "*.aivp");
        chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                              [this] (const FileChooser& fc)
                              {
                                  auto f = fc.getResult();
                                  if (f == File()) return;
                                  if (! f.hasFileExtension ("aivp")) f = f.withFileExtension ("aivp");
                                  if (proc.saveUserPreset (f)) refreshPresetList();
                              });
    };

    // A/B
    for (auto* b : { &aButton, &bButton }) addAndMakeVisible (*b);
    addAndMakeVisible (copyButton);
    aButton.onClick = [this] { proc.switchToSlot (0); updateABButtons(); };
    bButton.onClick = [this] { proc.switchToSlot (1); updateABButtons(); };
    copyButton.onClick = [this] { proc.copyCurrentToOtherSlot(); };
    copyButton.setTooltip ("Copia a configuração atual para o outro slot");
    updateABButtons();

    // Bypass
    addAndMakeVisible (bypassButton);
    bypassButton.setClickingTogglesState (true);
    bypassAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, ParamIDs::bypass, bypassButton);

    setSize (kW, kH);
    startTimerHz (30);
}

AIVoiceProEditor::~AIVoiceProEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void AIVoiceProEditor::refreshPresetList()
{
    presetBox.clear (dontSendNotification);
    presetBox.addSectionHeading ("FACTORY");
    for (int i = 0; i < aivp::kNumFactoryPresets; ++i)
        presetBox.addItem (aivp::kFactoryPresets[i].name, i + 1);

    userPresets = AIVoiceProProcessor::getUserPresetFolder().findChildFiles (File::findFiles, false, "*.aivp");
    userPresets.sort();
    if (! userPresets.isEmpty())
    {
        presetBox.addSeparator();
        presetBox.addSectionHeading ("USER");
        for (int i = 0; i < userPresets.size(); ++i)
            presetBox.addItem (userPresets[i].getFileNameWithoutExtension(), 101 + i);
    }
    presetBox.setText (proc.currentPresetName, dontSendNotification);
    lastPresetName = proc.currentPresetName;
}

void AIVoiceProEditor::presetChosen()
{
    const int id = presetBox.getSelectedId();
    if (id >= 1 && id <= aivp::kNumFactoryPresets)
        proc.setCurrentProgram (id - 1);
    else if (id >= 101 && id - 101 < userPresets.size())
        proc.loadUserPreset (userPresets[id - 101]);
    lastPresetName = proc.currentPresetName;
}

void AIVoiceProEditor::updateABButtons()
{
    aButton.setToggleState (proc.getActiveSlot() == 0, dontSendNotification);
    bButton.setToggleState (proc.getActiveSlot() == 1, dontSendNotification);
    copyButton.setButtonText (proc.getActiveSlot() == 0 ? "A>B" : "B>A");
}

void AIVoiceProEditor::timerCallback()
{
    auto& m = proc.meters;
    inMeter.setValue (m.inPeak.exchange (-100.0f));
    outMeter.setValue (m.outPeak.exchange (-100.0f));
    const float grComp = m.grComp.exchange (0.0f), grLim = m.grLim.exchange (0.0f);
    grMeter.setValue (grComp + grLim);
    spectrum.update();

    auto val = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load() * 0.01f; };
    const float A = val (ParamIDs::amount);
    const bool byp = proc.apvts.getRawParameterValue (ParamIDs::bypass)->load() > 0.5f;
    const float ch = val (ParamIDs::character) * A, co = val (ParamIDs::compression) * A;

    const float acts[] = {
        m.plosive.exchange (0.0f) / 6.0f + 0.15f,
        m.grExp.exchange (0.0f) / 8.0f,
        std::abs (m.levGain.load()) / 8.0f,
        0.25f + 0.5f * A,
        m.grDyn.exchange (0.0f) / 4.0f,
        m.grReso.exchange (0.0f) / 4.0f,
        m.grDeEss.exchange (0.0f) / 6.0f,
        m.harmonics.load(),
        grComp / 6.0f,
        m.grDen.exchange (0.0f) / 10.0f * val (ParamIDs::depth),
        grLim / 2.0f };
    const bool ons[] = {
        true, ch > 0.005f, (ch + co) > 0.005f, A > 0.005f, A > 0.005f, val (ParamIDs::smooth) * A > 0.005f,
        val (ParamIDs::deesser) * A > 0.005f,
        (val (ParamIDs::warmth) + val (ParamIDs::clarity) + val (ParamIDs::metallic)) * A > 0.005f,
        co > 0.005f, val (ParamIDs::depth) * A > 0.005f, true };
    for (int i = 0; i < chips.size(); ++i)
        chips[i]->setState (ons[i] && ! byp, byp ? 0.0f : acts[i]);

    if (++footerCounter >= 30) { footerCounter = 0; repaint (getWidth() - 360, getHeight() - 16, 360, 16); }

    if (proc.currentPresetName != lastPresetName)
    {
        presetBox.setText (proc.currentPresetName, dontSendNotification);
        lastPresetName = proc.currentPresetName;
    }
}

void AIVoiceProEditor::paint (Graphics& g)
{
    // fundo
    ColourGradient bg (Theme::bg1, 0, 0, Theme::bg0, 0, (float) getHeight(), false);
    g.setGradientFill (bg);
    g.fillAll();
    // brilho sutil
    ColourGradient glow (Theme::violet.withAlpha (0.10f), (float) getWidth() * 0.5f, 380.0f,
                         Colours::transparentBlack, (float) getWidth() * 0.5f + 520.0f, 380.0f, true);
    g.setGradientFill (glow);
    g.fillRect (getLocalBounds());

    // cabeçalho
    auto header = getLocalBounds().removeFromTop (64).toFloat();
    g.setColour (Colours::black.withAlpha (0.35f));
    g.fillRect (header);
    g.setColour (Theme::edge);
    g.drawHorizontalLine (64, 0, (float) getWidth());
    ColourGradient line (Theme::cyan.withAlpha (0.0f), 0, 64, Theme::cyan.withAlpha (0.0f), (float) getWidth(), 64, false);
    line.addColour (0.3, Theme::cyan.withAlpha (0.7f));
    line.addColour (0.7, Theme::violet.withAlpha (0.7f));
    g.setGradientFill (line);
    g.fillRect (0.0f, 63.0f, (float) getWidth(), 1.5f);

    // logotipo
    {
        Path icon;
        const float cx = 34, cy = 32;
        for (int i = 0; i < 7; ++i)
        {
            const float hgt = 6.0f + 18.0f * std::abs (std::sin (0.9f * (float) i + 0.4f));
            icon.addRoundedRectangle (cx - 15 + (float) i * 5.0f, cy - hgt * 0.5f, 3.0f, hgt, 1.5f);
        }
        ColourGradient ig (Theme::cyan, cx - 16, cy, Theme::violet, cx + 18, cy, false);
        g.setGradientFill (ig);
        g.fillPath (icon);
    }
    g.setFont (uiFont (24.0f, true));
    g.setColour (Theme::text);
    g.drawText ("AI VOICE", 60, 10, 120, 28, Justification::left);
    g.setColour (Theme::cyan);
    g.drawText ("PRO", 172, 10, 60, 28, Justification::left);
    g.setFont (uiFont (10.5f, true));
    g.setColour (Theme::dim);
    g.drawText ("NEURAL VOICE PROCESSOR", 61, 36, 220, 14, Justification::left);

    g.setFont (uiFont (10.0f, true));
    g.drawText ("PRESET", 300, 0, 60, 64, Justification::centredRight);

    // painel inferior
    auto lower = Rectangle<float> (16, 386, (float) getWidth() - 32, (float) getHeight() - 402);
    g.setColour (Theme::panel.withAlpha (0.65f));
    g.fillRoundedRectangle (lower, 10.0f);
    g.setColour (Theme::edge);
    g.drawRoundedRectangle (lower, 10.0f, 1.0f);
    // divisórias
    g.setColour (Theme::edge.withAlpha (0.7f));
    g.drawVerticalLine (262, lower.getY() + 16, lower.getBottom() - 16);
    g.drawVerticalLine (getWidth() - 190, lower.getY() + 16, lower.getBottom() - 16);

    // rodapé
    g.setFont (uiFont (10.0f));
    g.setColour (Theme::dim.withAlpha (0.7f));
    g.drawText (String ("v1.0  |  ") + String (proc.currentSampleRate.load() / 1000.0, 1) + " kHz  |  latency "
                    + String (1000.0 * proc.getLatencySamples() / jmax (1.0, proc.currentSampleRate.load()), 2) + " ms",
                getWidth() - 340, getHeight() - 15, 324, 12, Justification::right);
}

void AIVoiceProEditor::resized()
{
    // cabeçalho
    presetBox.setBounds (366, 15, 290, 34);
    saveButton.setBounds (664, 15, 64, 34);
    aButton.setBounds (752, 15, 40, 34);
    bButton.setBounds (796, 15, 40, 34);
    copyButton.setBounds (840, 15, 54, 34);
    bypassButton.setBounds (getWidth() - 160, 15, 144, 34);

    // medidores e espectro
    inMeter.setBounds (16, 80, 36, 292);
    outMeter.setBounds (getWidth() - 94, 80, 36, 292);
    grMeter.setBounds (getWidth() - 52, 80, 36, 292);
    spectrum.setBounds (64, 80, getWidth() - 172, 248);

    // chips de módulos
    {
        auto row = Rectangle<int> (64, 338, getWidth() - 172, 28);
        const int n = chips.size(), gap = 6;
        const int w = (row.getWidth() - gap * (n - 1)) / n;
        for (int i = 0; i < n; ++i) chips[i]->setBounds (row.getX() + i * (w + gap), row.getY(), w, row.getHeight());
    }

    // controles
    amountKnob->setBounds (34, 400, 212, 262);
    outputKnob->setBounds (getWidth() - 176, 446, 150, 180);

    auto grid = Rectangle<int> (276, 398, getWidth() - 190 - 276 - 10, 270);
    const int cols = 5, rows = 2;
    const int cw = grid.getWidth() / cols, rh = grid.getHeight() / rows;
    for (int i = 0; i < (int) knobs.size(); ++i)
    {
        int r = i < 5 ? 0 : 1;
        int c = i < 5 ? i : i - 5;
        int xOff = r == 1 ? cw / 2 : 0;    // segunda linha centralizada (4 knobs)
        knobs[(size_t) i]->setBounds (grid.getX() + xOff + c * cw + 6, grid.getY() + r * rh, cw - 12, rh - 4);
    }
}
