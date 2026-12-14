// AI VOICE PRO - Neural Voice Processor
// DspCommon.h : blocos básicos de DSP (C++ puro, sem dependência do JUCE)
#pragma once

#include <cmath>
#include <algorithm>
#include <vector>
#include <cstring>
#include <iterator>
#include <cstdlib>

namespace aivp
{
constexpr double kPi = 3.14159265358979323846;

inline float dbToGain (float db) noexcept       { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g) noexcept        { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }
inline float powToDb  (float p) noexcept        { return 10.0f * std::log10 (std::max (p, 1.0e-12f)); }
inline float clamp01  (float v) noexcept        { return std::min (1.0f, std::max (0.0f, v)); }
template <typename T> inline T lerp (T a, T b, T t) noexcept { return a + (b - a) * t; }

/** Coeficiente de um filtro de 1 polo para um tempo (ms) */
inline float timeCoef (float ms, double sr) noexcept
{
    if (ms <= 0.0f) return 0.0f;
    return (float) std::exp (-1.0 / (0.001 * ms * sr));
}

//==============================================================================
/** State Variable Filter TPT (Andrew Simper / Cytomic).
    Estável sob modulação, ideal para EQ dinâmica. Fornece LP/BP/HP simultaneamente
    e as formas Bell / Shelf com ganho exato. */
struct Svf
{
    enum class Type { lowpass, highpass, bandpass, bell, lowShelf, highShelf, allpass };

    void setup (Type t, double sr, double frequency, double q, double gainDb = 0.0) noexcept
    {
        type = t;
        freq = std::min (frequency, sr * 0.49);
        const double A = std::pow (10.0, gainDb / 40.0);
        double g = std::tan (kPi * freq / sr);
        double k = 1.0 / q;

        m0 = 1.0; m1 = 0.0; m2 = 0.0;
        switch (t)
        {
            case Type::lowpass:   m0 = 0; m1 = 0; m2 = 1; break;
            case Type::highpass:  m0 = 1; m1 = -k; m2 = -1; break;
            case Type::bandpass:  m0 = 0; m1 = k; m2 = 0; break;          // ganho de pico unitário
            case Type::allpass:   m0 = 1; m1 = -2.0 * k; m2 = 0; break;
            case Type::bell:      k = 1.0 / (q * A); m0 = 1; m1 = k * (A * A - 1.0); m2 = 0; break;
            case Type::lowShelf:  g /= std::sqrt (A); m0 = 1; m1 = k * (A - 1.0); m2 = A * A - 1.0; break;
            case Type::highShelf: g *= std::sqrt (A); m0 = A * A; m1 = k * (1.0 - A) * A; m2 = 1.0 - A * A; break;
        }
        kk = k;
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    inline float process (float x) noexcept
    {
        tick (x);
        return (float) (m0 * v0 + m1 * v1 + m2 * v2);
    }

    /** Executa o filtro e deixa v0 (entrada), v1 (banda) e v2 (passa-baixa) disponíveis */
    inline void tick (float x) noexcept
    {
        v0 = x;
        const double v3 = v0 - ic2;
        v1 = a1 * ic1 + a2 * v3;
        v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0 * v1 - ic1;
        ic2 = 2.0 * v2 - ic2;
    }

    inline float lp() const noexcept    { return (float) v2; }
    inline float bp() const noexcept    { return (float) (kk * v1); }   // banda normalizada (pico = 1)
    inline float hp() const noexcept    { return (float) (v0 - kk * v1 - v2); }

    void reset() noexcept { ic1 = ic2 = v0 = v1 = v2 = 0.0; }

    Type type = Type::bell;
    double freq = 1000.0;
    double a1 = 0, a2 = 0, a3 = 0, m0 = 1, m1 = 0, m2 = 0, kk = 1;
    double ic1 = 0, ic2 = 0, v0 = 0, v1 = 0, v2 = 0;
};

//==============================================================================
/** Seguidor de envelope (potência) com ataque/release independentes */
struct EnvFollower
{
    void setup (double sr, float attackMs, float releaseMs) noexcept
    {
        att = timeCoef (attackMs, sr);
        rel = timeCoef (releaseMs, sr);
    }
    inline float processPow (float xSquared) noexcept
    {
        const float c = xSquared > env ? att : rel;
        env = xSquared + c * (env - xSquared);
        return env;
    }
    void reset (float v = 0.0f) noexcept { env = v; }
    float att = 0, rel = 0, env = 0;
};

/** Suavizador de 1 polo para ganhos de controle (attack/release em dB) */
struct GainSmoother
{
    void setup (double sr, float attackMs, float releaseMs) noexcept
    {
        att = timeCoef (attackMs, sr);
        rel = timeCoef (releaseMs, sr);
    }
    /** 'target' é a redução em dB (>=0). Ataque quando a redução aumenta. */
    inline float process (float target) noexcept
    {
        const float c = target > value ? att : rel;
        value = target + c * (value - target);
        return value;
    }
    void reset (float v = 0.0f) noexcept { value = v; }
    float att = 0, rel = 0, value = 0;
};

/** Rampa linear para parâmetros (evita "zipper noise") */
struct LinearRamp
{
    void reset (double sr, double rampSeconds, float initial) noexcept
    {
        steps = std::max (1, (int) (sr * rampSeconds));
        current = target = initial; remaining = 0; inc = 0;
    }
    void setTarget (float t) noexcept
    {
        if (std::fabs (t - target) < 1.0e-9f) return;
        target = t; remaining = steps; inc = (target - current) / (float) steps;
    }
    inline float next() noexcept
    {
        if (remaining > 0) { current += inc; if (--remaining == 0) current = target; }
        return current;
    }
    /** avança n amostras de uma vez */
    inline float skip (int n) noexcept
    {
        if (remaining <= 0) return current;
        if (n >= remaining) { current = target; remaining = 0; }
        else { current += inc * (float) n; remaining -= n; }
        return current;
    }
    bool isRamping() const noexcept { return remaining > 0; }
    float current = 0, target = 0, inc = 0;
    int steps = 1, remaining = 0;
};

/** Curva de compressão com joelho suave. Retorna redução de ganho em dB (>=0). */
inline float softKneeGR (float levelDb, float thrDb, float ratio, float kneeDb) noexcept
{
    const float over = levelDb - thrDb;
    const float slope = 1.0f - 1.0f / std::max (1.0f, ratio);
    if (2.0f * over <= -kneeDb) return 0.0f;
    if (2.0f * std::fabs (over) < kneeDb)
    {
        const float t = over + kneeDb * 0.5f;
        return slope * t * t / (2.0f * kneeDb);
    }
    return slope * over;
}

/** Linha de atraso simples */
struct DelayLine
{
    void prepare (int maxSamples) { buf.assign ((size_t) std::max (1, maxSamples + 1), 0.0f); pos = 0; }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); pos = 0; }
    inline float process (float x, int delay) noexcept
    {
        const int n = (int) buf.size();
        buf[(size_t) pos] = x;
        int r = pos - delay; if (r < 0) r += n;
        const float y = buf[(size_t) r];
        if (++pos >= n) pos = 0;
        return y;
    }
    std::vector<float> buf;
    int pos = 0;
};
} // namespace aivp
