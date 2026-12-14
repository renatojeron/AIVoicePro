// AI VOICE PRO - Neural Voice Processor
#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    juce::String pctText (float v, int)   { return juce::String (juce::roundToInt (v)) + " %"; }
    juce::String dbText  (float v, int)   { return (v > 0 ? "+" : "") + juce::String (v, 1) + " dB"; }
    float pctValue (const juce::String& t) { return t.retainCharacters ("0123456789.-").getFloatValue(); }

    const char* kMacroIDs[] = { ParamIDs::amount, ParamIDs::character, ParamIDs::metallic, ParamIDs::warmth,
                                ParamIDs::clarity, ParamIDs::presence, ParamIDs::smooth, ParamIDs::depth,
                                ParamIDs::deesser, ParamIDs::compression };
    const char* kMacroNames[] = { "AI VOICE AMOUNT", "AI CHARACTER", "METALLIC", "WARMTH", "CLARITY", "PRESENCE",
                                  "SMOOTH", "DEPTH", "DE-ESSER", "COMPRESSION" };
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout AIVoiceProProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> ps;
    const auto& d = aivp::kFactoryPresets[0];
    const float defaults[] = { d.amount, d.character, d.metallic, d.warmth, d.clarity, d.presence,
                               d.smooth, d.depth, d.deesser, d.compression };

    for (int i = 0; i < 10; ++i)
        ps.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { kMacroIDs[i], 1 }, kMacroNames[i],
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), defaults[i],
            juce::AudioParameterFloatAttributes().withLabel ("%")
                .withStringFromValueFunction (pctText).withValueFromStringFunction (pctValue)));

    ps.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::output, 1 }, "OUTPUT",
        juce::NormalisableRange<float> (-18.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction (dbText).withValueFromStringFunction (pctValue)));

    ps.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ParamIDs::bypass, 1 }, "BYPASS", false));

    return { ps.begin(), ps.end() };
}

AIVoiceProProcessor::AIVoiceProProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "AIVoicePro", createLayout())
{
    for (int i = 0; i < 10; ++i) rawParams[(size_t) i] = apvts.getRawParameterValue (kMacroIDs[i]);
    rawParams[10] = apvts.getRawParameterValue (ParamIDs::output);
    bypassParam = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter (ParamIDs::bypass));
    slots[0] = apvts.copyState();
    slots[1] = apvts.copyState();
}

//==============================================================================
bool AIVoiceProProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (in != out) return false;
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void AIVoiceProProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int nch = std::max (1, getTotalNumOutputChannels());
    engine.prepare (sampleRate, samplesPerBlock, nch);
    engine.setParams (readParams());
    engine.setBypass (bypassParam != nullptr && bypassParam->get());
    engine.reset();
    setLatencySamples (engine.getLatencySamples());
    floatBuffer.setSize (nch, samplesPerBlock);
    preIn.assign ((size_t) samplesPerBlock, 0.0f);
    currentSampleRate = sampleRate;
}

aivp::EngineParams AIVoiceProProcessor::readParams() const
{
    aivp::EngineParams p;
    float* dst[] = { &p.amount, &p.character, &p.metallic, &p.warmth, &p.clarity, &p.presence,
                     &p.smooth, &p.depth, &p.deesser, &p.compression };
    for (int i = 0; i < 10; ++i) *dst[i] = rawParams[(size_t) i]->load() * 0.01f;
    p.outputDb = rawParams[10]->load();
    return p;
}

void AIVoiceProProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    processInternal (buffer);
}

void AIVoiceProProcessor::processBlock (juce::AudioBuffer<double>& buffer, juce::MidiBuffer&)
{
    processInternal (buffer);
}

template <typename SampleType>
void AIVoiceProProcessor::processInternal (juce::AudioBuffer<SampleType>& buffer)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    for (int c = numIn; c < numOut; ++c) buffer.clear (c, 0, numSamples);
    if (numSamples == 0) return;

    const int nch = std::min (buffer.getNumChannels(), std::max (1, numOut));

    // Ponteiros float (converte se o host trabalha em double)
    float* chans[2] = { nullptr, nullptr };
    if constexpr (std::is_same_v<SampleType, float>)
    {
        for (int c = 0; c < std::min (nch, 2); ++c) chans[c] = buffer.getWritePointer (c);
    }
    else
    {
        if (floatBuffer.getNumSamples() < numSamples || floatBuffer.getNumChannels() < nch)
            floatBuffer.setSize (nch, numSamples, false, false, true);
        for (int c = 0; c < std::min (nch, 2); ++c)
        {
            auto* src = buffer.getReadPointer (c);
            auto* dst = floatBuffer.getWritePointer (c);
            for (int i = 0; i < numSamples; ++i) dst[i] = (float) src[i];
            chans[c] = dst;
        }
    }

    // Entrada para o analisador
    if ((int) preIn.size() < numSamples) preIn.resize ((size_t) numSamples);
    for (int i = 0; i < numSamples; ++i)
    {
        float s = chans[0][i];
        if (nch > 1) s = 0.5f * (s + chans[1][i]);
        preIn[(size_t) i] = s;
    }

    engine.setParams (readParams());
    engine.setBypass (bypassParam != nullptr && bypassParam->get());
    engine.process (chans, std::min (nch, 2), numSamples);

    if constexpr (! std::is_same_v<SampleType, float>)
    {
        for (int c = 0; c < std::min (nch, 2); ++c)
        {
            auto* dst = buffer.getWritePointer (c);
            for (int i = 0; i < numSamples; ++i) dst[i] = (SampleType) chans[c][i];
        }
    }

    // Espectro (mono) - entrada atrasada não é necessária para visualização
    int wp = specWritePos.load (std::memory_order_relaxed);
    for (int i = 0; i < numSamples; ++i)
    {
        float o = chans[0][i];
        if (nch > 1) o = 0.5f * (o + chans[1][i]);
        specIn[(size_t) wp] = preIn[(size_t) i];
        specOut[(size_t) wp] = o;
        if (++wp >= kSpecSize) wp = 0;
    }
    specWritePos.store (wp, std::memory_order_release);

    // Medidores
    const auto& m = engine.getMeters();
    auto peakHold = [] (std::atomic<float>& a, float v) { if (v > a.load()) a.store (v); };
    peakHold (meters.inPeak, m.inPeakDb);
    peakHold (meters.outPeak, m.outPeakDb);
    meters.inRms = m.inRmsDb;   meters.outRms = m.outRmsDb;
    peakHold (meters.grExp, m.grExpander);
    meters.levGain = m.levelerGainDb;
    peakHold (meters.grDyn, m.grDynEq);
    peakHold (meters.grReso, m.grReso);
    peakHold (meters.grDeEss, m.grDeEss);
    peakHold (meters.grComp, m.grComp);
    peakHold (meters.grLim, m.grLimiter);
    peakHold (meters.grDen, m.grDensity);
    peakHold (meters.plosive, m.plosiveCut);
    meters.harmonics = m.harmonics;
    meters.speech = m.speechActive;
}

//==============================================================================
void AIVoiceProProcessor::applyPresetValues (const aivp::FactoryPreset& p)
{
    const float vals[] = { p.amount, p.character, p.metallic, p.warmth, p.clarity, p.presence,
                           p.smooth, p.depth, p.deesser, p.compression };
    for (int i = 0; i < 10; ++i)
        if (auto* prm = apvts.getParameter (kMacroIDs[i]))
            prm->setValueNotifyingHost (prm->convertTo0to1 (vals[i]));
    if (auto* prm = apvts.getParameter (ParamIDs::output))
        prm->setValueNotifyingHost (prm->convertTo0to1 (p.outputDb));
}

void AIVoiceProProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= aivp::kNumFactoryPresets) return;
    currentProgram = index;
    currentPresetName = aivp::kFactoryPresets[index].name;
    applyPresetValues (aivp::kFactoryPresets[index]);
}

const juce::String AIVoiceProProcessor::getProgramName (int index)
{
    if (index < 0 || index >= aivp::kNumFactoryPresets) return {};
    return aivp::kFactoryPresets[index].name;
}

//==============================================================================
void AIVoiceProProcessor::switchToSlot (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == activeSlot) return;
    slots[activeSlot] = apvts.copyState();
    activeSlot = slot;
    if (slots[slot].isValid())
    {
        // mantém o bypass atual (comparação A/B é feita com o processamento ligado)
        const bool byp = bypassParam->get();
        apvts.replaceState (slots[slot].createCopy());
        bypassParam->setValueNotifyingHost (byp ? 1.0f : 0.0f);
    }
}

void AIVoiceProProcessor::copyCurrentToOtherSlot()
{
    slots[1 - activeSlot] = apvts.copyState();
}

//==============================================================================
void AIVoiceProProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetName", currentPresetName, nullptr);
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("activeSlot", activeSlot, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void AIVoiceProProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            currentPresetName = vt.getProperty ("presetName", currentPresetName).toString();
            currentProgram = (int) vt.getProperty ("program", 0);
            apvts.replaceState (vt);
            slots[0] = slots[1] = apvts.copyState();
            activeSlot = 0;
        }
    }
}

//==============================================================================
juce::File AIVoiceProProcessor::getUserPresetFolder()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("AI Voice Pro").getChildFile ("Presets");
    dir.createDirectory();
    return dir;
}

bool AIVoiceProProcessor::saveUserPreset (const juce::File& file)
{
    auto state = apvts.copyState();
    state.removeProperty ("presetName", nullptr);
    state.removeProperty ("program", nullptr);
    state.removeProperty ("activeSlot", nullptr);
    auto xml = state.createXml();
    if (xml == nullptr) return false;
    // bypass não é salvo no preset
    for (auto* child : xml->getChildIterator())
        if (child->getStringAttribute ("id") == ParamIDs::bypass) { xml->removeChildElement (child, true); break; }
    if (! xml->writeTo (file)) return false;
    currentPresetName = file.getFileNameWithoutExtension();
    return true;
}

bool AIVoiceProProcessor::loadUserPreset (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return false;
    for (auto* child : xml->getChildIterator())
    {
        const auto id = child->getStringAttribute ("id");
        if (id == ParamIDs::bypass) continue;
        if (auto* prm = apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) child->getDoubleAttribute ("value")));
    }
    currentPresetName = file.getFileNameWithoutExtension();
    return true;
}

//==============================================================================
juce::AudioProcessorEditor* AIVoiceProProcessor::createEditor()
{
    return new AIVoiceProEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AIVoiceProProcessor();
}
