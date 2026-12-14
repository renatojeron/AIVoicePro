// AI VOICE PRO - Neural Voice Processor
// VoiceEngine.h : motor completo de processamento vocal (C++ puro, independente do JUCE)
//
// Cadeia:
//  1  Passa-altas inteligente (Butterworth 24 dB/oct + guarda dinâmica de plosivas)
//  2  Limpeza adaptativa (expansor com rastreamento automático do ruído de fundo)
//  3  Nivelador de voz (AGC lento, só atua quando há fala -> uniformidade de volume)
//  4  Equalizador paramétrico de 7 bandas (corpo, calor, lama, nasal, presença, brilho, ar)
//  5  EQ dinâmica para frequências problemáticas (lama ~300 Hz, aspereza ~3.2 kHz)
//  6  Controle de ressonâncias (24 bandas, cada uma comparada às vizinhas)
//  7  De-esser inteligente (detecção relativa banda sibilante x banda larga, split-band)
//  8  Estágio harmônico 2x oversampling (saturação quente + exciter par/ímpar)
//  9  Compressor multibanda (3 bandas Linkwitz-Riley, release dependente do programa)
// 10  Densidade / profundidade (compressão paralela) + brilho metálico sutil
// 11  Limiter de saída com lookahead (teto -1 dBFS)
#pragma once

#include "DspCommon.h"
#include "Oversampler2x.h"
#include <array>

namespace aivp
{
struct EngineParams
{
    // Todos em 0..1, exceto outputDb
    float amount = 0.8f;       // AI VOICE AMOUNT
    float character = 0.7f;    // AI CHARACTER
    float metallic = 0.25f;
    float warmth = 0.45f;
    float clarity = 0.6f;
    float presence = 0.55f;
    float smooth = 0.6f;
    float depth = 0.45f;
    float deesser = 0.55f;
    float compression = 0.6f;
    float outputDb = 0.0f;     // -18..+12
};

struct EngineMeters
{
    float inPeakDb = -100, outPeakDb = -100, inRmsDb = -100, outRmsDb = -100;
    float grExpander = 0, levelerGainDb = 0, grDynEq = 0, grReso = 0, grDeEss = 0;
    float grComp = 0, grLimiter = 0, grDensity = 0, plosiveCut = 0;
    float harmonics = 0;       // quantidade de harmônicos adicionada (0..1, indicativo)
    bool  speechActive = false;
};

class VoiceEngine
{
public:
    static constexpr int kMaxCh = 2;
    static constexpr int kResoBands = 24;
    static constexpr int kSub = 16;            // tamanho do sub-bloco de controle

    void prepare (double sampleRate, int /*maxBlock*/, int numChannels)
    {
        sr = sampleRate;
        nch = std::min (kMaxCh, std::max (1, numChannels));

        lookahead = (int) std::lround (0.0015 * sr);
        latency = Oversampler2x::kLatencyBase + lookahead;

        // rampas de parâmetros (50 ms)
        for (auto& r : ramps) r.reset (sr, 0.05, 0.0f);
        outRamp.reset (sr, 0.05, 1.0f);
        paramsSet = false;

        for (int c = 0; c < kMaxCh; ++c)
        {
            auto& s = ch[c];
            s.hp1.setup (Svf::Type::highpass, sr, 70.0, 0.5412);
            s.hp2.setup (Svf::Type::highpass, sr, 70.0, 1.3066);
            s.plosLp.setup (Svf::Type::lowpass, sr, 120.0, 0.707);
            for (int b = 0; b < 2; ++b) s.dyn[b].setup (Svf::Type::bandpass, sr, dynFreq[b], dynQ[b]);
            for (int b = 0; b < kResoBands; ++b) s.reso[b].setup (Svf::Type::bandpass, sr, resoFreq (b), 8.0);
            s.deHp.setup (Svf::Type::highpass, sr, 4500.0, 0.707);
            s.deDet.setup (Svf::Type::bandpass, sr, 6800.0, 0.9);
            const double sr2 = sr * 2.0;
            s.warmLp.setup (Svf::Type::lowpass, sr2, 650.0, 0.707);
            s.warmDc.setup (Svf::Type::highpass, sr2, 30.0, 0.707);
            s.exHp.setup (Svf::Type::highpass, sr2, 2800.0, 0.707);
            s.exPost1.setup (Svf::Type::highpass, sr2, 4200.0, 0.707);
            s.exPost2.setup (Svf::Type::highpass, sr2, 4200.0, 0.707);
            s.xLo.setup (Svf::Type::lowpass, sr, 220.0, 0.70710678);   // estágio 1 compartilhado (LP/HP)
            s.xLo2L.setup (Svf::Type::lowpass, sr, 220.0, 0.70710678);
            s.xLo2H.setup (Svf::Type::highpass, sr, 220.0, 0.70710678);
            s.xHi.setup (Svf::Type::lowpass, sr, 3200.0, 0.70710678);
            s.xHi2L.setup (Svf::Type::lowpass, sr, 3200.0, 0.70710678);
            s.xHi2H.setup (Svf::Type::highpass, sr, 3200.0, 0.70710678);
            s.xAp.setup (Svf::Type::allpass, sr, 3200.0, 0.70710678);
            s.sheenHp.setup (Svf::Type::highpass, sr, 5000.0, 0.707);
            s.sheenDelay.prepare ((int) (0.002 * sr) + 2);
            s.limDelay.prepare (lookahead + 2);
            s.dryDelay.prepare (latency + 2);
        }
        sheenSamples = std::max (1, (int) std::lround (0.00055 * sr));

        // detectores
        plosFast.setup (sr, 0.5f, 60.0f);
        plosSlow.setup (sr, 400.0f, 400.0f);
        plosFull.setup (sr, 0.5f, 60.0f);
        plosGain.setup (sr, 0.5f, 70.0f);

        expDet.setup (sr, 5.0f, 40.0f);
        expGain.setup (sr, 120.0f, 2.0f);            // fechar devagar, abrir rápido
        holdSamples = (int) (0.08 * sr);

        levDet.setup (sr, 400.0f, 400.0f);
        levDet.reset (dbToPowF (-20.0f));

        for (int b = 0; b < 2; ++b)
        {
            dynBandEnv[b].setup (sr, 5.0f, 80.0f);
            dynGain[b].setup (sr, 4.0f, 90.0f);
        }
        dynFullEnv.setup (sr, 5.0f, 80.0f);

        for (int b = 0; b < kResoBands; ++b)
        {
            resoEnv[b].setup (sr, 2.0f, 40.0f);
            resoGain[b].setup (sr, 3.0f, 60.0f);
        }

        deSibEnv.setup (sr, 0.4f, 45.0f);
        deFullEnv.setup (sr, 0.4f, 45.0f);
        deGain.setup (sr, 0.8f, 60.0f);

        const float compAtt[3] = { 14.0f, 8.0f, 4.0f };
        for (int b = 0; b < 3; ++b)
        {
            compDet[b].setup (sr, 5.0f, 5.0f);
            compFast[b].setup (sr, compAtt[b], 70.0f);
            compSlow[b].setup (sr, compAtt[b] * 6.0f, 450.0f);
            compMakeupTrack[b].setup (sr, 1500.0f, 1500.0f);
        }
        denDet.setup (sr, 3.0f, 3.0f);
        denGain.setup (sr, 2.0f, 140.0f);
        denMakeupTrack.setup (sr, 1500.0f, 1500.0f);

        limRelease = timeCoef (80.0f, sr);
        limHistory.assign ((size_t) lookahead + 1, 1.0f);
        limBox.assign ((size_t) std::max (1, lookahead), 1.0f);

        reset();
    }

    void reset()
    {
        for (auto& s : ch)
        {
            for (Svf* f : s.all()) f->reset();
            s.sheenDelay.reset(); s.limDelay.reset(); s.dryDelay.reset();
            s.os.reset();
        }
        plosFast.reset(); plosSlow.reset(); plosFull.reset(); plosGain.reset();
        expDet.reset(); expGain.reset(); holdCounter = 0; noiseFloorDb = -70.0f;
        levDet.reset (dbToPowF (-20.0f)); levGainDb = 0.0f;
        for (int b = 0; b < 2; ++b) { dynBandEnv[b].reset(); dynGain[b].reset(); dynC[b] = 0; }
        dynFullEnv.reset();
        for (int b = 0; b < kResoBands; ++b) { resoEnv[b].reset(); resoGain[b].reset(); resoC[b] = 0; }
        deSibEnv.reset(); deFullEnv.reset(); deGain.reset(); deC = 0;
        for (int b = 0; b < 3; ++b) { compDet[b].reset(); compFast[b].reset(); compSlow[b].reset(); compMakeupTrack[b].reset(); compGain[b] = 1; }
        denDet.reset(); denGain.reset(); denMakeupTrack.reset();
        std::fill (limHistory.begin(), limHistory.end(), 1.0f);
        std::fill (limBox.begin(), limBox.end(), 1.0f);
        limHistPos = limBoxPos = 0; limBoxSum = (double) limBox.size(); limState = 1.0f;
        bypassMix = bypassTarget;
        eqDirty = true;
    }

    int getLatencySamples() const noexcept { return latency; }

    void setParams (const EngineParams& p) noexcept
    {
        const float v[kNumMacros] = { p.amount, p.character, p.metallic, p.warmth, p.clarity,
                                      p.presence, p.smooth, p.depth, p.deesser, p.compression };
        if (! paramsSet)
        {
            for (int i = 0; i < kNumMacros; ++i) ramps[i].reset (sr, 0.05, v[i]);
            outRamp.reset (sr, 0.05, dbToGain (p.outputDb));
            paramsSet = true;
            eqDirty = true;
        }
        else
        {
            for (int i = 0; i < kNumMacros; ++i) ramps[i].setTarget (v[i]);
            outRamp.setTarget (dbToGain (p.outputDb));
        }
    }

    /** bypass com crossfade suave (latência compensada) */
    void setBypass (bool b) noexcept { bypassTarget = b ? 1.0f : 0.0f; }

    const EngineMeters& getMeters() const noexcept { return meters; }

    //==========================================================================
    void process (float* const* data, int numChannels, int numSamples) noexcept
    {
        const int nc = std::min (numChannels, nch);
        EngineMeters m;
        double inSum = 0.0, outSum = 0.0;
        float inPk = 0.0f, outPk = 0.0f;

        for (int start = 0; start < numSamples; start += kSub)
        {
            const int n = std::min (kSub, numSamples - start);
            updateControl (n);

            for (int i = start; i < start + n; ++i)
            {
                float x[kMaxCh] = { 0.0f, 0.0f };
                for (int c = 0; c < nc; ++c)
                {
                    x[c] = data[c][i];
                    if (! std::isfinite (x[c])) x[c] = 0.0f;
                    inPk = std::max (inPk, std::fabs (x[c]));
                    inSum += (double) x[c] * x[c];
                }
                float dry[kMaxCh] = { x[0], x[1] };

                processFrame (x, nc);

                // bypass com crossfade (sinal seco atrasado = latência do processamento)
                bypassMix += (bypassTarget - bypassMix) * bypassCoef;
                if (std::fabs (bypassTarget - bypassMix) < 1.0e-4f) bypassMix = bypassTarget;
                for (int c = 0; c < nc; ++c)
                {
                    const float d = ch[c].dryDelay.process (dry[c], latency);
                    float y = x[c] + (d - x[c]) * bypassMix;
                    data[c][i] = y;
                    outPk = std::max (outPk, std::fabs (y));
                    outSum += (double) y * y;
                }
            }

            m.grExpander = std::max (m.grExpander, expGain.value);
            m.grDynEq    = std::max (m.grDynEq, std::max (dynGain[0].value, dynGain[1].value));
            float rmax = 0.0f; for (auto& g : resoGain) rmax = std::max (rmax, g.value);
            m.grReso     = std::max (m.grReso, rmax);
            m.grDeEss    = std::max (m.grDeEss, deGain.value);
            float cmax = 0.0f; for (int b = 0; b < 3; ++b) cmax = std::max (cmax, -gainToDb (compGain[b]));
            m.grComp     = std::max (m.grComp, cmax);
            m.grDensity  = std::max (m.grDensity, denGain.value);
            m.plosiveCut = std::max (m.plosiveCut, plosGain.value);
        }

        // copia blocos restantes para canais extras (ex.: mono->estéreo não processado)
        for (int c = nc; c < numChannels; ++c)
            std::memcpy (data[c], data[0], sizeof (float) * (size_t) numSamples);

        const float denom = (float) std::max (1, numSamples * std::max (1, nc));
        m.inPeakDb  = gainToDb (inPk);
        m.outPeakDb = gainToDb (outPk);
        m.inRmsDb   = powToDb ((float) (inSum / denom));
        m.outRmsDb  = powToDb ((float) (outSum / denom));
        m.levelerGainDb = levGainDb;
        m.grLimiter = -gainToDb (minLimGainBlock);
        minLimGainBlock = 1.0f;
        m.harmonics = harmonicsAmt;
        m.speechActive = speechActive;
        meters = m;
    }

private:
    //==========================================================================
    enum Macro { mAmount, mChar, mMetal, mWarm, mClar, mPres, mSmooth, mDepth, mDeEss, mComp, kNumMacros };

    struct Channel
    {
        Svf hp1, hp2, plosLp;
        Svf eq[7];
        Svf dyn[2];
        Svf reso[kResoBands];
        Svf deHp, deDet;
        Svf warmLp, warmDc, exHp, exPost1, exPost2;
        Svf xLo, xLo2L, xLo2H, xHi, xHi2L, xHi2H, xAp;
        Svf sheenHp;
        DelayLine sheenDelay, limDelay, dryDelay;
        Oversampler2x os;

        std::vector<Svf*> all()
        {
            std::vector<Svf*> v { &hp1, &hp2, &plosLp, &deHp, &deDet, &warmLp, &warmDc, &exHp, &exPost1, &exPost2,
                                  &xLo, &xLo2L, &xLo2H, &xHi, &xHi2L, &xHi2H, &xAp, &sheenHp };
            for (auto& f : eq) v.push_back (&f);
            for (auto& f : dyn) v.push_back (&f);
            for (auto& f : reso) v.push_back (&f);
            return v;
        }
    };

    static float dbToPowF (float db) noexcept { return std::pow (10.0f, db * 0.1f); }
    static double resoFreq (int b) { return 600.0 * std::pow (10000.0 / 600.0, (double) b / (kResoBands - 1)); }

    const double dynFreq[2] = { 300.0, 3200.0 };
    const double dynQ[2]    = { 1.4, 2.0 };

    //==========================================================================
    // Valores de controle derivados das macros (calculados por sub-bloco)
    struct Ctrl
    {
        float hpfFreq = 70, plosDepthDb = 0, expRangeDb = 0, levStrength = 0;
        float eqDb[7] {};
        float dynMaxDb[2] {}, dynRelThr[2] {};
        float resoMaxDb = 0;
        float deRelThr = 0, deMaxDb = 0;
        float warmMix = 0, exEven = 0, exOdd = 0;
        float compRatio[3] { 1, 1, 1 }, compThr[3] { 0, 0, 0 };
        float denMix = 0, sheenMix = 0, makeup = 1;
    } ctl;

    static constexpr double eqFreq[7] = { 110.0, 220.0, 380.0, 1000.0, 3000.0, 5200.0, 9500.0 };
    static constexpr double eqQ[7]    = { 0.7,   0.9,   1.2,   1.4,    1.0,    1.6,    0.7 };

    void updateControl (int n) noexcept
    {
        float v[kNumMacros];
        bool changed = false;
        for (int i = 0; i < kNumMacros; ++i)
        {
            changed |= ramps[i].isRamping();
            v[i] = ramps[i].skip (n);
        }
        outGainStart = outRamp.current;
        outRamp.skip (n);

        // ---------------------------------------------------------------
        // Mapeamento macro -> parâmetros internos (escalado por AI VOICE AMOUNT)
        const float A  = v[mAmount];
        const float chA = v[mChar] * A, me = v[mMetal] * A, wa = v[mWarm] * A, cl = v[mClar] * A;
        const float pr = v[mPres] * A, sm = v[mSmooth] * A, de = v[mDepth] * A;
        const float ds = v[mDeEss] * A, co = v[mComp] * A;

        ctl.hpfFreq     = 55.0f + 35.0f * chA;
        ctl.plosDepthDb = 12.0f * std::min (1.0f, 0.4f + chA);
        ctl.plosDepthDb *= std::min (1.0f, A * 1.5f);
        ctl.expRangeDb  = 14.0f * chA;
        ctl.levStrength = clamp01 (0.5f * chA + 1.0f * co);

        // EQ estática (dB)  [110 LS, 220, 380, 1k, 3k, 5.2k, 9.5k HS]
        ctl.eqDb[0] =  3.2f * de + 2.0f * wa - 1.2f * cl;
        ctl.eqDb[1] =  3.0f * wa + 1.0f * de - 0.5f * cl;
        ctl.eqDb[2] = -2.5f * chA - 1.5f * cl - 1.0f * me - 1.0f * pr + 0.5f * wa;
        ctl.eqDb[3] = -1.5f * chA - 0.6f * sm;
        ctl.eqDb[4] =  2.2f * pr + 0.8f * cl - 1.2f * sm;
        ctl.eqDb[5] =  1.8f * pr + 2.8f * me + 0.6f * cl - 0.8f * sm;
        ctl.eqDb[6] =  3.5f * cl + 1.8f * chA + 1.6f * me - 1.2f * wa;

        // EQ dinâmica
        ctl.dynMaxDb[0]  = 6.0f * clamp01 (0.5f * chA + 0.5f * cl + 0.3f * de * 0.0f);
        ctl.dynRelThr[0] = -4.0f;    // lama: banda 300 Hz relativa ao sinal total
        ctl.dynMaxDb[1]  = 6.0f * clamp01 (0.55f * sm + 0.3f * chA + 0.25f * pr + 0.2f * me);
        ctl.dynRelThr[1] = -11.0f;   // aspereza: banda 3.2 kHz

        ctl.resoMaxDb = 9.0f * clamp01 (0.85f * sm + 0.3f * chA);

        // De-esser: limiar relativo (sibilância x total) e redução máxima
        ctl.deRelThr = 2.0f - 16.0f * v[mDeEss] * std::min (1.0f, A * 1.4f);
        ctl.deMaxDb  = ds > 0.001f ? (4.0f + 12.0f * ds) : 0.0f;

        // Estágio harmônico
        ctl.warmMix = 0.9f * wa + 0.25f * de;
        ctl.exEven  = 1.1f * cl + 0.3f * chA;
        ctl.exOdd   = 1.3f * me;
        harmonicsAmt = clamp01 ((ctl.warmMix + ctl.exEven + ctl.exOdd) / 2.5f);

        // Multibanda (limiares relativos ao nível nivelado de -20 dBFS RMS)
        ctl.compRatio[0] = 1.0f + 1.6f * co;
        ctl.compRatio[1] = 1.0f + 2.6f * co;
        ctl.compRatio[2] = 1.0f + 2.2f * co;
        ctl.compThr[0] = -27.0f + 6.0f * (1.0f - co);
        ctl.compThr[1] = -26.0f + 6.0f * (1.0f - co);
        ctl.compThr[2] = -34.0f + 6.0f * (1.0f - co);

        ctl.denMix   = 0.55f * de;
        ctl.sheenMix = 0.13f * me;
        ctl.makeup   = dbToGain (3.0f * co);   // ganho de loudness após a compressão

        // Recalcula coeficientes quando necessário
        if (changed || eqDirty)
        {
            for (int c = 0; c < nch; ++c)
            {
                auto& s = ch[c];
                s.hp1.setup (Svf::Type::highpass, sr, ctl.hpfFreq, 0.5412);
                s.hp2.setup (Svf::Type::highpass, sr, ctl.hpfFreq, 1.3066);
                for (int b = 0; b < 7; ++b)
                {
                    const auto t = b == 0 ? Svf::Type::lowShelf : (b == 6 ? Svf::Type::highShelf : Svf::Type::bell);
                    s.eq[b].setup (t, sr, eqFreq[b], eqQ[b], ctl.eqDb[b]);
                }
            }
            eqDirty = false;
        }

        // ---------------------------------------------------------------
        // Detectores atualizados por sub-bloco
        // Plosivas: energia grave rápida vs média lenta e vs banda larga
        {
            const float fastDb = powToDb (plosFast.env), slowDb = powToDb (plosSlow.env), fullDb = powToDb (plosFull.env);
            float target = 0.0f;
            const float burst = fastDb - slowDb - 6.0f;
            const float dominance = fastDb - fullDb + 3.0f;   // graves dominando o sinal
            if (burst > 0.0f && dominance > 0.0f && fastDb > -45.0f)
                target = std::min (ctl.plosDepthDb, burst * 1.2f);
            plosTarget = target;
        }

        // Expansor / rastreamento de ruído de fundo
        {
            const float lvl = powToDb (expDet.env);
            const float dt = (float) n / (float) sr;
            if (lvl < noiseFloorDb) noiseFloorDb += (lvl - noiseFloorDb) * std::min (1.0f, dt / 0.05f);
            else                    noiseFloorDb += 2.5f * dt;   // sobe devagar (2.5 dB/s)
            noiseFloorDb = std::min (-38.0f, std::max (-96.0f, noiseFloorDb));

            const float thr = noiseFloorDb + 9.0f;
            speechActive = lvl > thr + 4.0f && lvl > -62.0f;
            if (lvl > thr) holdCounter = holdSamples; else holdCounter = std::max (0, holdCounter - n);
            float red = 0.0f;
            if (holdCounter <= 0 && lvl < thr) red = std::min (ctl.expRangeDb, (thr - lvl) * 1.0f);
            expTarget = red;
        }

        // Nivelador (AGC)
        {
            const float lvl = powToDb (levDet.env);
            float target = ctl.levStrength * (-20.0f - lvl);
            const float k = std::min (1.0f, ctl.levStrength * 1.5f);
            target = std::min (18.0f * k, std::max (-12.0f * k, target));   // até +18 dB / -12 dB
            const float coef = timeCoef (250.0f, sr / (double) n);
            levGainDb = target + coef * (levGainDb - target);
        }

        // EQ dinâmica
        {
            const float fullDb = powToDb (dynFullEnv.env);
            for (int b = 0; b < 2; ++b)
            {
                const float over = powToDb (dynBandEnv[b].env) - fullDb - ctl.dynRelThr[b];
                const float cut = (over > 0.0f && fullDb > -60.0f) ? std::min (ctl.dynMaxDb[b], over * 0.7f) : 0.0f;
                dynTarget[b] = cut;
            }
        }

        // Ressonâncias: cada banda comparada à média ponderada das vizinhas
        {
            float dbv[kResoBands];
            for (int b = 0; b < kResoBands; ++b) dbv[b] = powToDb (resoEnv[b].env);
            for (int b = 0; b < kResoBands; ++b)
            {
                float sum = 0.0f, w = 0.0f;
                for (int o = -3; o <= 3; ++o)
                {
                    if (o >= -1 && o <= 1) continue;          // vizinhas imediatas se sobrepõem à banda
                    const int j = b + o;
                    if (j < 0 || j >= kResoBands) continue;
                    const float wt = (o == -2 || o == 2) ? 1.0f : 0.7f;
                    sum += wt * dbv[j]; w += wt;
                }
                const float edge = (b < 3 || b > kResoBands - 4) ? 2.0f : 0.0f;
                const float excess = dbv[b] - sum / w - (1.5f + edge);
                resoTarget[b] = (excess > 0.0f && dbv[b] > -70.0f) ? std::min (ctl.resoMaxDb, excess * 1.7f) : 0.0f;
            }
        }

        // De-esser
        {
            const float sibDb = powToDb (deSibEnv.env), fullDb = powToDb (deFullEnv.env);
            const float over = (sibDb - fullDb) - ctl.deRelThr;
            deTarget = (over > 0.0f && sibDb > -50.0f) ? std::min (ctl.deMaxDb, over * 1.0f + 1.5f) : 0.0f;
            if (ctl.deMaxDb <= 0.0f) deTarget = 0.0f;
        }

        // Multibanda: alvos de redução
        for (int b = 0; b < 3; ++b)
            compTarget[b] = softKneeGR (powToDb (compDet[b].env), ctl.compThr[b], ctl.compRatio[b], 8.0f);

        denTarget = softKneeGR (powToDb (denDet.env), -32.0f, 6.0f, 6.0f);
    }

    //==========================================================================
    inline void processFrame (float* x, int nc) noexcept
    {
        // 1) Passa-altas + guarda de plosivas -------------------------------------
        float lowPow = 0.0f, fullPow = 0.0f;
        for (int c = 0; c < nc; ++c)
        {
            auto& s = ch[c];
            x[c] = s.hp2.process (s.hp1.process (x[c]));
            s.plosLp.tick (x[c]);
            lowPow = std::max (lowPow, s.plosLp.lp() * s.plosLp.lp());
            fullPow = std::max (fullPow, x[c] * x[c]);
        }
        plosFast.processPow (lowPow);
        plosSlow.processPow (lowPow);
        plosFull.processPow (fullPow);
        const float pg = plosGain.process (plosTarget);
        const float pc = 1.0f - dbToGainFast (-pg);
        for (int c = 0; c < nc; ++c) x[c] -= pc * ch[c].plosLp.lp();

        // 2) Expansor de limpeza --------------------------------------------------
        float p = 0.0f;
        for (int c = 0; c < nc; ++c) p = std::max (p, x[c] * x[c]);
        expDet.processPow (p);
        const float eg = dbToGainFast (-expGain.process (expTarget));

        // 3) Nivelador ------------------------------------------------------------
        if (speechActive) levDet.processPow (p);
        const float lg = dbToGainFast (levGainDb) * eg;
        for (int c = 0; c < nc; ++c) x[c] *= lg;

        // 4) EQ estática ----------------------------------------------------------
        for (int c = 0; c < nc; ++c)
            for (auto& f : ch[c].eq) x[c] = f.process (x[c]);

        // 5) EQ dinâmica ----------------------------------------------------------
        float full = 0.0f, band[2] = { 0.0f, 0.0f };
        for (int c = 0; c < nc; ++c) full = std::max (full, x[c] * x[c]);
        dynFullEnv.processPow (full);
        for (int b = 0; b < 2; ++b)
        {
            dynC[b] = 1.0f - dbToGainFast (-dynGain[b].process (dynTarget[b]));
        }
        for (int c = 0; c < nc; ++c)
        {
            const float in = x[c];
            float y = in;
            for (int b = 0; b < 2; ++b)
            {
                auto& f = ch[c].dyn[b];
                f.tick (in);
                const float bp = f.bp();
                band[b] = std::max (band[b], bp * bp);
                y -= dynC[b] * bp;
            }
            x[c] = y;
        }
        for (int b = 0; b < 2; ++b) dynBandEnv[b].processPow (band[b]);

        // 6) Ressonâncias ---------------------------------------------------------
        float rp[kResoBands] {};
        for (int b = 0; b < kResoBands; ++b) resoC[b] = 1.0f - dbToGainFast (-resoGain[b].process (resoTarget[b]));
        for (int c = 0; c < nc; ++c)
        {
            const float in = x[c];
            float y = in;
            for (int b = 0; b < kResoBands; ++b)
            {
                auto& f = ch[c].reso[b];
                f.tick (in);
                const float bp = f.bp();
                rp[b] = std::max (rp[b], bp * bp);
                y -= resoC[b] * 0.7f * bp;   // bandas sobrepostas: peso reduzido
            }
            x[c] = y;
        }
        for (int b = 0; b < kResoBands; ++b) resoEnv[b].processPow (rp[b]);

        // 7) De-esser ------------------------------------------------------------
        float sib = 0.0f, fp = 0.0f;
        for (int c = 0; c < nc; ++c)
        {
            ch[c].deDet.tick (x[c]);
            const float b = ch[c].deDet.bp();
            sib = std::max (sib, b * b);
            fp = std::max (fp, x[c] * x[c]);
        }
        deSibEnv.processPow (sib);
        deFullEnv.processPow (fp);
        deC = 1.0f - dbToGainFast (-deGain.process (deTarget));
        for (int c = 0; c < nc; ++c)
        {
            ch[c].deHp.tick (x[c]);
            x[c] -= deC * ch[c].deHp.hp();
        }

        // 8) Estágio harmônico (2x oversampling) ---------------------------------
        for (int c = 0; c < nc; ++c)
        {
            auto& s = ch[c];
            float u[2];
            s.os.upsample (x[c], u[0], u[1]);
            for (float& v : u)
            {
                // Saturação quente (harmônicos pares/ímpares suaves na região grave-média)
                s.warmLp.tick (v);
                float w = std::max (-1.5f, std::min (1.5f, s.warmLp.lp() * 2.5f));
                float hW = (0.5f * w * w - 0.16f * w * w * w) * (1.0f / 2.5f);
                hW = s.warmDc.process (hW);

                // Exciter (pares = doçura/brilho, ímpares = definição metálica)
                s.exHp.tick (v);
                float e = std::max (-1.5f, std::min (1.5f, s.exHp.hp() * 5.0f));
                float hE = (ctl.exEven * 0.5f * e * e + ctl.exOdd * 0.45f * e * e * e) * (1.0f / 5.0f);
                hE = s.exPost2.process (s.exPost1.process (hE));

                v = v + ctl.warmMix * hW + hE;
            }
            x[c] = s.os.downsample (u[0], u[1]);
        }

        // 9) Compressor multibanda (Linkwitz-Riley 4ª ordem, 220 Hz / 3.2 kHz) ----
        float bands[kMaxCh][3];
        float bp3[3] = { 0, 0, 0 };
        for (int c = 0; c < nc; ++c)
        {
            auto& s = ch[c];
            s.xLo.tick (x[c]);
            const float lo  = s.xLo2L.process (s.xLo.lp());
            const float rest = s.xLo2H.process (s.xLo.hp());
            s.xHi.tick (rest);
            const float mid = s.xHi2L.process (s.xHi.lp());
            const float hi  = s.xHi2H.process (s.xHi.hp());
            bands[c][0] = s.xAp.process (lo);   // alinhamento de fase do grave
            bands[c][1] = mid;
            bands[c][2] = hi;
            for (int b = 0; b < 3; ++b) bp3[b] = std::max (bp3[b], bands[c][b] * bands[c][b]);
        }
        for (int b = 0; b < 3; ++b)
        {
            compDet[b].processPow (bp3[b]);
            const float f = compFast[b].process (compTarget[b]);
            const float sl = compSlow[b].process (compTarget[b]);
            const float gr = std::max (f, sl);
            if (speechActive) compMakeupTrack[b].processPow (gr);    // média de GR (em dB)
            const float makeup = compMakeupTrack[b].env;   // preserva o equilíbrio tonal de longo prazo
            compGain[b] = dbToGainFast (-gr);
            compOut[b] = dbToGainFast (makeup - gr);
        }
        for (int c = 0; c < nc; ++c)
            x[c] = bands[c][0] * compOut[0] + bands[c][1] * compOut[1] + bands[c][2] * compOut[2];

        // 10) Densidade (compressão paralela) + brilho metálico -------------------
        float dp = 0.0f;
        for (int c = 0; c < nc; ++c) dp = std::max (dp, x[c] * x[c]);
        denDet.processPow (dp);
        const float dgr = denGain.process (denTarget);
        if (speechActive) denMakeupTrack.processPow (dgr);
        const float wetG = dbToGainFast (0.8f * denMakeupTrack.env - dgr);
        const float dm = ctl.denMix;
        const float norm = 1.0f / (1.0f + dm);
        for (int c = 0; c < nc; ++c)
        {
            auto& s = ch[c];
            float y = (x[c] + dm * x[c] * wetG) * norm;
            const float h = s.sheenHp.process (y);
            y += ctl.sheenMix * s.sheenDelay.process (h, sheenSamples);
            x[c] = y;
        }

        // 11) Ganho de saída + limiter com lookahead --------------------------------
        const float og = outRamp.current * ctl.makeup;   // rampas avançadas por sub-bloco
        float pk = 0.0f;
        for (int c = 0; c < nc; ++c) { x[c] *= og; pk = std::max (pk, std::fabs (x[c])); }

        const float req = pk > kCeiling ? kCeiling / pk : 1.0f;
        limHistory[(size_t) limHistPos] = req;
        if (++limHistPos >= (int) limHistory.size()) limHistPos = 0;
        float held = 1.0f;
        for (float h : limHistory) held = std::min (held, h);
        limState = held < limState ? held : held + limRelease * (limState - held);
        limBoxSum += (double) limState - (double) limBox[(size_t) limBoxPos];
        limBox[(size_t) limBoxPos] = limState;
        if (++limBoxPos >= (int) limBox.size()) limBoxPos = 0;
        const float lgain = std::min (1.0f, (float) (limBoxSum / (double) limBox.size()));
        minLimGainBlock = std::min (minLimGainBlock, lgain);

        for (int c = 0; c < nc; ++c)
        {
            float y = ch[c].limDelay.process (x[c], lookahead) * lgain;
            x[c] = std::max (-0.999f, std::min (0.999f, y));    // proteção final
        }
    }

    static inline float dbToGainFast (float db) noexcept { return std::exp (db * 0.11512925f); }

    static constexpr float kCeiling = 0.8913f;   // -1 dBFS

    double sr = 44100.0;
    int nch = 2, lookahead = 66, latency = 97;
    Channel ch[kMaxCh];

    LinearRamp ramps[kNumMacros];
    LinearRamp outRamp;
    float outGainStart = 1.0f;
    bool paramsSet = false, eqDirty = true;

    EnvFollower plosFast, plosSlow, plosFull; GainSmoother plosGain; float plosTarget = 0;
    EnvFollower expDet; GainSmoother expGain; float expTarget = 0, noiseFloorDb = -70; int holdCounter = 0, holdSamples = 3500;
    bool speechActive = false;
    EnvFollower levDet; float levGainDb = 0;
    EnvFollower dynBandEnv[2], dynFullEnv; GainSmoother dynGain[2]; float dynTarget[2] {}, dynC[2] {};
    EnvFollower resoEnv[kResoBands]; GainSmoother resoGain[kResoBands]; float resoTarget[kResoBands] {}, resoC[kResoBands] {};
    EnvFollower deSibEnv, deFullEnv; GainSmoother deGain; float deTarget = 0, deC = 0;
    float harmonicsAmt = 0;
    EnvFollower compDet[3]; GainSmoother compFast[3], compSlow[3]; EnvFollower compMakeupTrack[3];
    float compTarget[3] {}, compGain[3] { 1, 1, 1 }, compOut[3] { 1, 1, 1 };
    EnvFollower denDet; GainSmoother denGain; EnvFollower denMakeupTrack; float denTarget = 0;
    int sheenSamples = 24;

    std::vector<float> limHistory, limBox;
    int limHistPos = 0, limBoxPos = 0;
    double limBoxSum = 1.0;
    float limState = 1.0f, limRelease = 0.0f, minLimGainBlock = 1.0f;

    float bypassTarget = 0.0f, bypassMix = 0.0f;
    const float bypassCoef = 0.0015f;

    EngineMeters meters;
};
} // namespace aivp
