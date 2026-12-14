// AI VOICE PRO - Bancada de testes offline do motor DSP (sem JUCE)
// Compilar: g++ -O2 -std=c++17 -I. OfflineTest.cpp -o offline_test
// Uso:      ./offline_test [voz.wav] [pasta_saida]
#include "VoiceEngine.h"
#include "Presets.h"
#include <cstdio>
#include <cstdint>
#include <string>
#include <random>
#include <chrono>
#include <fstream>

using namespace aivp;

// ---------------------------------------------------------------- WAV simples
static bool readWav (const std::string& path, std::vector<float>& out, int& sr)
{
    std::ifstream f (path, std::ios::binary);
    if (! f) return false;
    char hdr[12]; f.read (hdr, 12);
    int ch = 1, bits = 16, fmt = 1;
    while (f)
    {
        char id[4]; uint32_t sz = 0;
        f.read (id, 4); f.read ((char*) &sz, 4);
        if (! f) break;
        if (std::string (id, 4) == "fmt ")
        {
            std::vector<char> d (sz); f.read (d.data(), sz);
            fmt = *(uint16_t*) &d[0]; ch = *(uint16_t*) &d[2]; sr = (int) *(uint32_t*) &d[4]; bits = *(uint16_t*) &d[14];
            if (fmt == 0xFFFE && sz >= 26) fmt = *(uint16_t*) &d[24];   // WAVE_FORMAT_EXTENSIBLE
        }
        else if (std::string (id, 4) == "data")
        {
            std::vector<char> d (sz); f.read (d.data(), sz);
            const int bps = bits / 8; const size_t n = sz / (size_t) (bps * ch);
            out.resize (n);
            for (size_t i = 0; i < n; ++i)
            {
                const char* p = &d[i * (size_t) bps * (size_t) ch];
                if (fmt == 3 && bits == 32) out[i] = *(const float*) p;
                else if (bits == 16) out[i] = *(const int16_t*) p / 32768.0f;
                else if (bits == 24) { int v = (uint8_t) p[0] | ((uint8_t) p[1] << 8) | ((int8_t) p[2] << 16); out[i] = v / 8388608.0f; }
                else if (bits == 32) out[i] = *(const int32_t*) p / 2147483648.0f;
            }
            return true;
        }
        else f.seekg (sz + (sz & 1), std::ios::cur);
    }
    return false;
}

static void writeWav (const std::string& path, const std::vector<float>& x, int sr)
{
    std::ofstream f (path, std::ios::binary);
    const uint32_t dataBytes = (uint32_t) x.size() * 4;
    auto w32 = [&] (uint32_t v) { f.write ((const char*) &v, 4); };
    auto w16 = [&] (uint16_t v) { f.write ((const char*) &v, 2); };
    f.write ("RIFF", 4); w32 (36 + dataBytes); f.write ("WAVE", 4);
    f.write ("fmt ", 4); w32 (16); w16 (3); w16 (1); w32 ((uint32_t) sr); w32 ((uint32_t) sr * 4); w16 (4); w16 (32);
    f.write ("data", 4); w32 (dataBytes); f.write ((const char*) x.data(), dataBytes);
}

// ---------------------------------------------------------------- utilidades
static EngineParams fromPreset (const FactoryPreset& p)
{
    EngineParams e;
    e.amount = p.amount / 100.0f; e.character = p.character / 100.0f; e.metallic = p.metallic / 100.0f;
    e.warmth = p.warmth / 100.0f; e.clarity = p.clarity / 100.0f; e.presence = p.presence / 100.0f;
    e.smooth = p.smooth / 100.0f; e.depth = p.depth / 100.0f; e.deesser = p.deesser / 100.0f;
    e.compression = p.compression / 100.0f; e.outputDb = p.outputDb;
    return e;
}

static std::vector<float> runEngine (const std::vector<float>& in, int sr, const EngineParams& p, int block, double* rtf = nullptr,
                                     EngineMeters* lastMeters = nullptr, float* maxGrLim = nullptr)
{
    VoiceEngine e;
    e.prepare (sr, block, 1);
    e.setParams (p);
    std::vector<float> out = in;
    auto t0 = std::chrono::high_resolution_clock::now();
    float gl = 0;
    for (size_t pos = 0; pos < out.size(); pos += (size_t) block)
    {
        const int n = (int) std::min ((size_t) block, out.size() - pos);
        float* d[1] = { out.data() + pos };
        e.process (d, 1, n);
        gl = std::max (gl, e.getMeters().grLimiter);
    }
    auto t1 = std::chrono::high_resolution_clock::now();
    if (rtf) *rtf = std::chrono::duration<double> (t1 - t0).count() / ((double) in.size() / sr);
    if (lastMeters) *lastMeters = e.getMeters();
    if (maxGrLim) *maxGrLim = gl;
    // compensar latência para análise
    const int L = e.getLatencySamples();
    std::vector<float> aligned (out.size(), 0.0f);
    for (size_t i = (size_t) L; i < out.size(); ++i) aligned[i - (size_t) L] = out[i];
    return aligned;
}

// energia por banda usando filtros passa-banda do próprio motor
static void bandEnergies (const std::vector<float>& x, int sr, float* outDb)
{
    const double edges[7] = { 20, 200, 500, 2000, 5000, 10000, 20000 };
    for (int b = 0; b < 6; ++b)
    {
        Svf h1, h2, l1, l2;
        h1.setup (Svf::Type::highpass, sr, edges[b], 0.5412); h2.setup (Svf::Type::highpass, sr, edges[b], 1.3066);
        l1.setup (Svf::Type::lowpass, sr, std::min (edges[b + 1], sr * 0.45), 0.5412); l2.setup (Svf::Type::lowpass, sr, std::min (edges[b + 1], sr * 0.45), 1.3066);
        double s = 0;
        for (float v : x) { float y = l2.process (l1.process (h2.process (h1.process (v)))); s += (double) y * y; }
        outDb[b] = powToDb ((float) (s / (double) x.size()));
    }
}

// desvio-padrão do nível (janelas de 300 ms) nos trechos em que a ENTRADA tem fala
static float levelSpread (const std::vector<float>& x, int sr, const std::vector<float>& ref, float gateDb = -38.0f)
{
    const int w = (int) (0.3 * sr);
    std::vector<float> lv;
    for (size_t i = 0; i + (size_t) w < std::min (x.size(), ref.size()); i += (size_t) w)
    {
        double s = 0, r = 0;
        for (int k = 0; k < w; ++k) { s += (double) x[i + (size_t) k] * x[i + (size_t) k]; r += (double) ref[i + (size_t) k] * ref[i + (size_t) k]; }
        if (powToDb ((float) (r / w)) > gateDb) lv.push_back (powToDb ((float) (s / w)));
    }
    if (lv.size() < 2) return 0;
    double m = 0; for (float v : lv) m += v; m /= lv.size();
    double v2 = 0; for (float v : lv) v2 += (v - m) * (v - m);
    return (float) std::sqrt (v2 / lv.size());
}

static float rmsDb (const std::vector<float>& x) { double s = 0; for (float v : x) s += (double) v * v; return powToDb ((float) (s / std::max<size_t> (1, x.size()))); }
static float peakDb (const std::vector<float>& x) { float p = 0; for (float v : x) p = std::max (p, std::fabs (v)); return gainToDb (p); }
static bool allFinite (const std::vector<float>& x) { for (float v : x) if (! std::isfinite (v)) return false; return true; }

// reamostragem linear simples (somente para gerar material de teste)
static std::vector<float> resample (const std::vector<float>& x, int srIn, int srOut)
{
    if (srIn == srOut) return x;
    std::vector<float> y ((size_t) ((double) x.size() * srOut / srIn));
    for (size_t i = 0; i < y.size(); ++i)
    {
        double p = (double) i * srIn / srOut; size_t k = (size_t) p; double f = p - (double) k;
        float a = x[std::min (k, x.size() - 1)], b = x[std::min (k + 1, x.size() - 1)];
        y[i] = (float) (a + (b - a) * f);
    }
    return y;
}

int failures = 0;
#define CHECK(cond, msg) do { if (! (cond)) { ++failures; std::printf ("  [FALHA] %s\n", msg); } else std::printf ("  [ok] %s\n", msg); } while (0)

int main (int argc, char** argv)
{
    std::string voicePath = argc > 1 ? argv[1] : "voice48.wav";
    std::string outDir = argc > 2 ? argv[2] : ".";
    std::vector<float> voice; int vsr = 48000;
    if (! readWav (voicePath, voice, vsr))
    {
        // Sem arquivo: gera uma "voz" sintética (pulsos glotais + formantes + sibilantes + ruído de sala)
        std::printf ("Arquivo %s nao encontrado: usando voz sintetica.\n", voicePath.c_str());
        vsr = 48000; voice.assign ((size_t) vsr * 12, 0.0f);
        std::mt19937 rng (3); std::normal_distribution<float> nd (0.0f, 1.0f);
        Svf f1, f2, f3, sib; sib.setup (Svf::Type::highpass, vsr, 4500, 0.7);
        double ph = 0;
        for (size_t i = 0; i < voice.size(); ++i)
        {
            const double t = (double) i / vsr;
            const int syl = (int) (t / 0.25);
            const double f0 = 115.0 + 25.0 * std::sin (t * 2.1) + 8.0 * std::sin (t * 13.0);
            ph += f0 / vsr; if (ph >= 1.0) ph -= 1.0;
            const float glot = ph < 0.4 ? (float) std::sin (ph / 0.4 * kPi) : 0.0f;
            if (i % 2048 == 0)
            {
                const double fa[3] = { 650 + 250 * std::sin (syl * 1.7), 1250 + 500 * std::sin (syl * 2.3), 2600 + 200 * std::sin (syl * 0.9) };
                f1.setup (Svf::Type::bandpass, vsr, fa[0], 6); f2.setup (Svf::Type::bandpass, vsr, fa[1], 8); f3.setup (Svf::Type::bandpass, vsr, fa[2], 10);
            }
            const double inSyl = std::fmod (t, 0.25) / 0.25;
            const bool pause = (syl % 9) == 8;
            const bool sibil = (syl % 5) == 3 && inSyl < 0.35;
            float env = pause ? 0.0f : (float) std::sin (inSyl * kPi);
            float v = (f1.process (glot) + 0.7f * f2.process (glot) + 0.4f * f3.process (glot)) * 0.5f * env;
            if (sibil) v = sib.process (nd (rng)) * 0.08f * (float) std::sin (inSyl / 0.35 * kPi);
            v += nd (rng) * 0.0008f;   // ruído de fundo
            voice[i] = v * 1.6f;
        }
    }
    std::printf ("Voz de teste: %s  (%d Hz, %.1f s)\n\n", voicePath.c_str(), vsr, voice.size() / (double) vsr);

    // ------------------------------------------------------------ 1. Latência
    std::printf ("1) Latencia e transparencia (AMOUNT = 0)\n");
    for (int sr : { 44100, 48000, 88200, 96000 })
    {
        VoiceEngine e; e.prepare (sr, 512, 1);
        EngineParams p; p.amount = 0.0f; e.setParams (p);
        std::vector<float> imp ((size_t) sr / 2, 0.0f); imp[1000] = 0.5f;
        float* d[1] = { imp.data() }; e.process (d, 1, (int) imp.size());
        size_t arg = 0; float mx = 0; for (size_t i = 0; i < imp.size(); ++i) if (std::fabs (imp[i]) > mx) { mx = std::fabs (imp[i]); arg = i; }
        char msg[200]; std::snprintf (msg, sizeof msg, "%d Hz: latencia informada %d, medida %d amostras (%.2f ms)", sr, e.getLatencySamples(), (int) arg - 1000, 1000.0 * e.getLatencySamples() / sr);
        CHECK (std::abs ((int) arg - 1000 - e.getLatencySamples()) <= 1, msg);   // filtros IIR (HPF/crossover) deslocam o pico em ate 1 amostra
    }
    {
        // ruído branco com AMOUNT 0: resposta deve ser plana acima de ~150 Hz
        std::mt19937 rng (1); std::normal_distribution<float> nd (0.0f, 0.05f);
        std::vector<float> wn (48000 * 4); for (auto& v : wn) v = nd (rng);
        EngineParams p; p.amount = 0.0f;
        auto y = runEngine (wn, 48000, p, 256);
        float a[6], b[6]; bandEnergies (wn, 48000, a); bandEnergies (y, 48000, b);
        float maxDev = 0; for (int k = 1; k < 6; ++k) maxDev = std::max (maxDev, std::fabs (b[k] - a[k]));
        char msg[200]; std::snprintf (msg, sizeof msg, "AMOUNT 0 e neutro: desvio maximo entre bandas 200 Hz-20 kHz = %.2f dB", maxDev);
        CHECK (maxDev < 0.5f, msg);
    }

    // ------------------------------------------------------------ 2. Presets x taxas
    std::printf ("\n2) Presets em todas as taxas de amostragem (voz de teste)\n");
    float inBands[6]; bandEnergies (voice, vsr, inBands);
    std::printf ("   Entrada: RMS %.1f dBFS, pico %.1f dBFS, variacao de nivel %.2f dB\n", rmsDb (voice), peakDb (voice), levelSpread (voice, vsr, voice));
    std::printf ("   %-22s %6s %7s %7s %7s | delta por banda dB: <200 200-500 0.5-2k 2-5k 5-10k >10k\n", "preset", "SR", "RMS", "pico", "var.dB");
    double worstRtf = 0;
    for (int sr : { 44100, 48000, 88200, 96000 })
    {
        auto v = resample (voice, vsr, sr);
        float ib[6]; bandEnergies (v, sr, ib);
        for (int i = 0; i < kNumFactoryPresets; ++i)
        {
            double rtf = 0; float glim = 0;
            auto y = runEngine (v, sr, fromPreset (kFactoryPresets[i]), 512, &rtf, nullptr, &glim);
            worstRtf = std::max (worstRtf, rtf);
            float ob[6]; bandEnergies (y, sr, ob);
            const float pk = peakDb (y);
            std::printf ("   %-22s %6d %7.1f %7.2f %7.2f |", kFactoryPresets[i].name, sr, rmsDb (y), pk, levelSpread (y, sr, v));
            for (int k = 0; k < 6; ++k) std::printf (" %+6.1f", (ob[k] - rmsDb (y)) - (ib[k] - rmsDb (v)));
            std::printf ("\n");
            if (! allFinite (y) || pk > -0.99f) { ++failures; std::printf ("  [FALHA] NaN ou pico acima do teto\n"); }
            if (sr == vsr)
            {
                std::string fn = outDir + "/out_" + std::to_string (i + 1) + ".wav";
                writeWav (fn, y, sr);
            }
        }
    }
    std::printf ("   (bandas mostradas relativas ao RMS total: mostra o equilibrio tonal, nao o volume)\n");
    {
        char msg[200]; std::snprintf (msg, sizeof msg, "CPU: pior caso %.2f%% de um nucleo (fator tempo real %.4f)", worstRtf * 100.0, worstRtf);
        CHECK (worstRtf < 0.25, msg);
    }

    // ------------------------------------------------------------ 3. Uniformidade de volume
    std::printf ("\n3) Uniformidade: voz com trecho 10 dB mais baixo\n");
    {
        auto v = voice; for (size_t i = v.size() / 2; i < v.size(); ++i) v[i] *= 0.316f;
        auto y = runEngine (v, vsr, fromPreset (kFactoryPresets[0]), 512);
        auto half = [] (const std::vector<float>& x, bool second) {
            std::vector<float> h (second ? x.begin() + (long) x.size() / 2 : x.begin(), second ? x.end() : x.begin() + (long) x.size() / 2);
            return rmsDb (h); };
        const float dIn = half (v, false) - half (v, true), dOut = half (y, false) - half (y, true);
        char msg[200]; std::snprintf (msg, sizeof msg, "diferenca entre metades: entrada %.1f dB -> saida %.1f dB", dIn, dOut);
        CHECK (dOut < dIn * 0.5f, msg);
    }

    // ------------------------------------------------------------ 4. Robustez
    std::printf ("\n4) Robustez\n");
    {
        // entrada muito quente (+12 dB, com clipping digital) e onda quadrada full-scale
        std::vector<float> hot (voice.size()); for (size_t i = 0; i < hot.size(); ++i) hot[i] = std::max (-1.0f, std::min (1.0f, voice[i] * 4.0f));
        EngineParams p = fromPreset (kFactoryPresets[4]); p.outputDb = 12.0f;
        auto y = runEngine (hot, vsr, p, 64);
        char msg[200]; std::snprintf (msg, sizeof msg, "entrada quente + OUTPUT +12 dB: pico de saida %.2f dBFS (teto -1)", peakDb (y));
        CHECK (allFinite (y) && peakDb (y) <= -0.99f, msg);
        std::vector<float> sq (vsr * 2); for (size_t i = 0; i < sq.size(); ++i) sq[i] = ((i / 55) % 2) ? 1.0f : -1.0f;
        auto y2 = runEngine (sq, vsr, p, 1);
        std::snprintf (msg, sizeof msg, "onda quadrada 0 dBFS, bloco de 1 amostra: pico %.2f dBFS", peakDb (y2));
        CHECK (allFinite (y2) && peakDb (y2) <= -0.99f, msg);
    }
    {
        // silêncio: sem ruído gerado, sem NaN e sem lentidão (denormais)
        std::vector<float> z (vsr * 5, 0.0f);
        double rtf = 0; auto y = runEngine (z, vsr, fromPreset (kFactoryPresets[0]), 512, &rtf);
        char msg[200]; std::snprintf (msg, sizeof msg, "silencio -> saida %.1f dBFS de pico, CPU %.2f%%", peakDb (y), rtf * 100.0);
        CHECK (peakDb (y) < -140.0f && allFinite (y), msg);
    }
    {
        // automação agressiva: todos os parâmetros mudando a cada 10 ms
        VoiceEngine e; e.prepare (vsr, 480, 1);
        std::mt19937 rng (7); std::uniform_real_distribution<float> u (0.0f, 1.0f);
        auto y = voice; float maxJump = 0, prev = 0; bool ok = true;
        for (size_t pos = 0; pos < y.size(); pos += 480)
        {
            EngineParams p; p.amount = u (rng); p.character = u (rng); p.metallic = u (rng); p.warmth = u (rng); p.clarity = u (rng);
            p.presence = u (rng); p.smooth = u (rng); p.depth = u (rng); p.deesser = u (rng); p.compression = u (rng); p.outputDb = -18.0f + 30.0f * u (rng);
            e.setParams (p);
            e.setBypass (u (rng) < 0.1f);
            int n = (int) std::min<size_t> (480, y.size() - pos);
            float* d[1] = { y.data() + pos }; e.process (d, 1, n);
        }
        for (float v : y) { if (! std::isfinite (v)) ok = false; maxJump = std::max (maxJump, std::fabs (v - prev)); prev = v; }
        char msg[200]; std::snprintf (msg, sizeof msg, "automacao aleatoria + bypass: sem NaN, pico %.2f dBFS, maior salto entre amostras %.3f", peakDb (y), maxJump);
        CHECK (ok && peakDb (y) <= -0.99f, msg);
    }
    {
        // estéreo: canais idênticos devem continuar idênticos (detecção vinculada)
        VoiceEngine e; e.prepare (vsr, 512, 2); e.setParams (fromPreset (kFactoryPresets[1]));
        auto l = voice, r = voice;
        for (size_t pos = 0; pos < l.size(); pos += 512)
        { int n = (int) std::min<size_t> (512, l.size() - pos); float* d[2] = { l.data() + pos, r.data() + pos }; e.process (d, 2, n); }
        float md = 0; for (size_t i = 0; i < l.size(); ++i) md = std::max (md, std::fabs (l[i] - r[i]));
        char msg[200]; std::snprintf (msg, sizeof msg, "estereo: diferenca L/R maxima %.2e", md);
        CHECK (md < 1e-6f, msg);
    }
    {
        // bypass: com bypass ligado a saída é a entrada atrasada (bit a bit após o crossfade)
        VoiceEngine e; e.prepare (vsr, 512, 1); e.setParams (fromPreset (kFactoryPresets[0])); e.setBypass (true); e.reset();
        auto y = voice;
        for (size_t pos = 0; pos < y.size(); pos += 512) { int n = (int) std::min<size_t> (512, y.size() - pos); float* d[1] = { y.data() + pos }; e.process (d, 1, n); }
        const int L = e.getLatencySamples(); float md = 0;
        for (size_t i = (size_t) L; i < y.size(); ++i) md = std::max (md, std::fabs (y[i] - voice[i - (size_t) L]));
        char msg[200]; std::snprintf (msg, sizeof msg, "bypass: diferenca maxima para a entrada atrasada %.2e", md);
        CHECK (md < 1e-6f, msg);
    }

    std::printf ("\n%s (%d falha%s)\n", failures == 0 ? "TODOS OS TESTES PASSARAM" : "HA FALHAS", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
