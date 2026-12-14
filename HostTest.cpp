// AI VOICE PRO - Teste de host: carrega o .vst3 compilado como um DAW faria
// Uso: AIVoiceProHostTest "caminho/AI VOICE PRO.vst3"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <cstdio>

using namespace juce;

static int failures = 0;
static void check (bool ok, const String& msg)
{
    if (! ok) ++failures;
    std::printf ("  [%s] %s\n", ok ? "ok" : "FALHA", msg.toRawUTF8());
}

static float peakOf (const AudioBuffer<float>& b)
{
    float p = 0; for (int c = 0; c < b.getNumChannels(); ++c) p = jmax (p, b.getMagnitude (c, 0, b.getNumSamples())); return p;
}
static bool finite (const AudioBuffer<float>& b)
{
    for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (c, i))) return false;
    return true;
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    if (argc < 2) { std::printf ("uso: %s plugin.vst3\n", argv[0]); return 2; }

    AudioPluginFormatManager fm;
    fm.addFormat (new VST3PluginFormat());
    OwnedArray<PluginDescription> found;
    VST3PluginFormat vst3;
    vst3.findAllTypesForFile (found, String::fromUTF8 (argv[1]));
    check (found.size() == 1, "VST3 encontrado e descrito pelo host: " + (found.isEmpty() ? String ("-") : found[0]->name + " / " + found[0]->manufacturerName + " / " + found[0]->category));
    if (found.isEmpty()) return 1;

    for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0 })
    {
        String err;
        auto inst = fm.createPluginInstance (*found[0], sr, 512, err);
        if (inst == nullptr) { check (false, "instanciar: " + err); return 1; }

        // layouts mono e estéreo
        for (int nch : { 2, 1 })
        {
            AudioProcessor::BusesLayout lay;
            lay.inputBuses.add (nch == 1 ? AudioChannelSet::mono() : AudioChannelSet::stereo());
            lay.outputBuses.add (nch == 1 ? AudioChannelSet::mono() : AudioChannelSet::stereo());
            const bool ok = inst->setBusesLayout (lay);
            inst->setRateAndBufferSizeDetails (sr, 512);
            inst->prepareToPlay (sr, 512);

            // voz sintética: pulsos glotais filtrados + ruído sibilante
            const int total = (int) sr * 3;
            AudioBuffer<float> buf (nch, 512);
            MidiBuffer midi;
            float maxPeak = 0; bool allFinite = true; double phase = 0; Random rnd (1);
            for (int pos = 0; pos < total; pos += 512)
            {
                for (int i = 0; i < 512; ++i)
                {
                    phase += 130.0 / sr; if (phase >= 1) phase -= 1;
                    const float t = (float) (pos + i) / (float) sr;
                    float v = (float) (phase < 0.08 ? std::sin (phase / 0.08 * MathConstants<double>::pi) : 0.0) * 0.6f;
                    if (std::fmod (t, 1.0f) > 0.8f) v = (rnd.nextFloat() * 2 - 1) * 0.15f;
                    for (int c = 0; c < nch; ++c) buf.setSample (c, i, v);
                }
                inst->processBlock (buf, midi);
                maxPeak = jmax (maxPeak, peakOf (buf));
                allFinite = allFinite && finite (buf);
            }
            check (ok && allFinite && maxPeak <= 0.8914f,
                   String (sr / 1000.0, 1) + " kHz " + (nch == 1 ? "mono  " : "stereo") + ": processa sem NaN, pico "
                   + String (Decibels::gainToDecibels (maxPeak), 2) + " dBFS, latencia " + String (inst->getLatencySamples()) + " amostras");
            inst->releaseResources();
        }

        if (sr == 48000.0)
        {
            // presets de fábrica (programs)
            const int np = inst->getNumPrograms();
            StringArray names; for (int i = 0; i < np; ++i) names.add (inst->getProgramName (i));
            check (np == 8, "presets de fabrica visiveis ao host (" + String (np) + "): " + names.joinIntoString (", "));

            // parâmetros
            auto params = inst->getParameters();
            StringArray pn; for (auto* p : params) pn.add (p->getName (32));
            check (params.size() >= 12, "parametros automatizaveis (" + String (params.size()) + "): " + pn.joinIntoString (", "));
            check (inst->getBypassParameter() != nullptr, "parametro de bypass exposto ao host");

            // troca de programa altera parâmetros
            inst->setCurrentProgram (5);   // AI DEEP
            float depthVal = -1;
            for (auto* p : params) if (p->getName (32) == "DEPTH") depthVal = p->getValue();
            check (std::abs (depthVal - 0.90f) < 0.01f, "preset AI DEEP aplicado (DEPTH = " + String (depthVal * 100.0f, 0) + " %)");

            // salvar/restaurar estado (projeto do DAW)
            MemoryBlock state; inst->getStateInformation (state);
            inst->setCurrentProgram (7);
            inst->setStateInformation (state.getData(), (int) state.getSize());
            float depthAfter = -1;
            for (auto* p : params) if (p->getName (32) == "DEPTH") depthAfter = p->getValue();
            check (std::abs (depthAfter - 0.90f) < 0.01f, "estado salvo e restaurado (" + String ((int) state.getSize()) + " bytes)");

            // editor
            if (inst->hasEditor())
            {
                std::unique_ptr<AudioProcessorEditor> ed (inst->createEditorIfNeeded());
                check (ed != nullptr && ed->getWidth() > 900, "interface criada (" + String (ed ? ed->getWidth() : 0) + " x " + String (ed ? ed->getHeight() : 0) + ")");
                if (ed)
                {
                    auto img = ed->createComponentSnapshot (ed->getLocalBounds());
                    PNGImageFormat png;
                    File f = File::getCurrentWorkingDirectory().getChildFile ("editor_snapshot.png");
                    f.deleteFile();
                    FileOutputStream os (f);
                    png.writeImageToStream (img, os);
                }
            }
        }
    }

    std::printf ("\n%s (%d falha%s)\n", failures == 0 ? "HOST TEST OK" : "HOST TEST COM FALHAS", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
