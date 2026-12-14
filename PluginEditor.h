// AI VOICE PRO - Interface gráfica
#pragma once

#include "PluginProcessor.h"

//==============================================================================
namespace Theme
{
    const juce::Colour bg0     { 0xff07090d };
    const juce::Colour bg1     { 0xff0e1219 };
    const juce::Colour panel   { 0xff121722 };
    const juce::Colour edge    { 0xff222a38 };
    const juce::Colour text    { 0xffd8e1ef };
    const juce::Colour dim     { 0xff6b7689 };
    const juce::Colour cyan    { 0xff35e0ff };
    const juce::Colour violet  { 0xff8f6bff };
    const juce::Colour amber   { 0xffffb547 };
    const juce::Colour red     { 0xffff4d6a };
    const juce::Colour green   { 0xff3dffa8 };
}

class AIVoiceLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AIVoiceLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    void drawLabel (juce::Graphics&, juce::Label&) override;
};

//==============================================================================
class SpectrumView : public juce::Component
{
public:
    explicit SpectrumView (AIVoiceProProcessor& p);
    void update();
    void paint (juce::Graphics&) override;

private:
    static constexpr int kOrder = 12, kSize = 1 << kOrder;
    AIVoiceProProcessor& proc;
    juce::dsp::FFT fft { kOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) kSize, juce::dsp::WindowingFunction<float>::blackmanHarris };
    std::array<float, 2 * kSize> work {};
    std::vector<float> smIn, smOut;      // dB suavizados por pixel
    void analyse (const std::array<float, AIVoiceProProcessor::kSpecSize>& src, int wp, std::vector<float>& dest);
    float xToFreq (float x) const;
};

//==============================================================================
class LevelMeter : public juce::Component
{
public:
    enum class Kind { level, gainReduction };
    LevelMeter (juce::String label, Kind k) : name (std::move (label)), kind (k) {}
    void setValue (float db);
    void paint (juce::Graphics&) override;
private:
    juce::String name;
    Kind kind;
    float value = -100.0f, peak = -100.0f;
    int peakHoldFrames = 0;
};

//==============================================================================
class ModuleChip : public juce::Component
{
public:
    explicit ModuleChip (juce::String t) : title (std::move (t)) {}
    void setState (bool enabled, float activity) { on = enabled; act = activity; repaint(); }
    void paint (juce::Graphics&) override;
private:
    juce::String title;
    bool on = false;
    float act = 0.0f;
};

//==============================================================================
class KnobWithLabel : public juce::Component
{
public:
    KnobWithLabel (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& title, bool big = false);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::Slider slider;
private:
    juce::String title;
    bool isBig;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

//==============================================================================
class AIVoiceProEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit AIVoiceProEditor (AIVoiceProProcessor&);
    ~AIVoiceProEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshPresetList();
    void presetChosen();
    void updateABButtons();

    AIVoiceProProcessor& proc;
    AIVoiceLookAndFeel lnf;

    SpectrumView spectrum;
    LevelMeter inMeter { "IN", LevelMeter::Kind::level }, outMeter { "OUT", LevelMeter::Kind::level },
               grMeter { "GR", LevelMeter::Kind::gainReduction };

    juce::ComboBox presetBox;
    juce::TextButton saveButton { "SAVE" }, aButton { "A" }, bButton { "B" }, copyButton { "A>B" }, bypassButton { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAtt;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Array<juce::File> userPresets;

    std::unique_ptr<KnobWithLabel> amountKnob, outputKnob;
    std::vector<std::unique_ptr<KnobWithLabel>> knobs;

    juce::OwnedArray<ModuleChip> chips;
    juce::String lastPresetName;
    int footerCounter = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AIVoiceProEditor)
};
