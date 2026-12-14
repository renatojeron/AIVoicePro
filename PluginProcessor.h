// AI VOICE PRO - Neural Voice Processor
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "VoiceEngine.h"
#include "Presets.h"
#include <array>
#include <atomic>

namespace ParamIDs
{
    inline constexpr const char* amount      = "amount";
    inline constexpr const char* character   = "character";
    inline constexpr const char* metallic    = "metallic";
    inline constexpr const char* warmth      = "warmth";
    inline constexpr const char* clarity     = "clarity";
    inline constexpr const char* presence    = "presence";
    inline constexpr const char* smooth      = "smooth";
    inline constexpr const char* depth       = "depth";
    inline constexpr const char* deesser     = "deesser";
    inline constexpr const char* compression = "compression";
    inline constexpr const char* output      = "output";
    inline constexpr const char* bypass      = "bypass";
}

class AIVoiceProProcessor : public juce::AudioProcessor
{
public:
    AIVoiceProProcessor();
    ~AIVoiceProProcessor() override = default;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;
    bool supportsDoublePrecisionProcessing() const override { return true; }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "AI VOICE PRO"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    //==========================================================================
    // Presets de fábrica (expostos ao host como "programs" - aparecem no Sound Forge)
    int getNumPrograms() override { return aivp::kNumFactoryPresets; }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    //==========================================================================
    // A/B
    void switchToSlot (int slot);         // 0 = A, 1 = B
    void copyCurrentToOtherSlot();
    int  getActiveSlot() const noexcept   { return activeSlot; }

    // Presets do usuário (arquivos .aivp em Documentos/AI Voice Pro/Presets)
    static juce::File getUserPresetFolder();
    bool saveUserPreset (const juce::File& file);
    bool loadUserPreset (const juce::File& file);
    juce::String currentPresetName { "ELEVENLABS INSPIRED" };

    //==========================================================================
    // Medidores (lidos pela interface)
    struct Meters
    {
        std::atomic<float> inPeak { -100.f }, outPeak { -100.f }, inRms { -100.f }, outRms { -100.f };
        std::atomic<float> grExp { 0 }, levGain { 0 }, grDyn { 0 }, grReso { 0 }, grDeEss { 0 };
        std::atomic<float> grComp { 0 }, grLim { 0 }, grDen { 0 }, plosive { 0 }, harmonics { 0 };
        std::atomic<bool>  speech { false };
    } meters;

    // Analisador de espectro: buffers circulares (entrada e saída, mono)
    static constexpr int kSpecSize = 8192;
    std::array<float, kSpecSize> specIn {}, specOut {};
    std::atomic<int> specWritePos { 0 };
    std::atomic<double> currentSampleRate { 44100.0 };

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    template <typename SampleType>
    void processInternal (juce::AudioBuffer<SampleType>& buffer);

    aivp::EngineParams readParams() const;
    void applyPresetValues (const aivp::FactoryPreset& p);

    aivp::VoiceEngine engine;
    juce::AudioBuffer<float> floatBuffer;        // para o modo de dupla precisão
    std::vector<float> preIn;                    // cópia da entrada para o analisador

    std::array<std::atomic<float>*, 11> rawParams {};
    juce::AudioParameterBool* bypassParam = nullptr;

    int currentProgram = 0;
    int activeSlot = 0;
    juce::ValueTree slots[2];

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AIVoiceProProcessor)
};
