// AI VOICE PRO - Oversampler 2x de fase linear (FIR meia-banda, janela de Kaiser)
// Usado no estágio harmônico (exciter + saturação) para evitar aliasing.
#pragma once
#include "DspCommon.h"

namespace aivp
{
class Oversampler2x
{
public:
    static constexpr int kTaps = 63;                      // ímpar -> latência inteira
    static constexpr int kLatencyBase = (kTaps - 1) / 2;  // em amostras da taxa original (up+down)

    Oversampler2x() { design(); }

    void reset()
    {
        std::fill (std::begin (upBuf), std::end (upBuf), 0.0f);
        std::fill (std::begin (dnBuf), std::end (dnBuf), 0.0f);
        upPos = dnPos = 0;
    }

    /** 1 amostra -> 2 amostras sobreamostradas */
    inline void upsample (float x, float& y0, float& y1) noexcept
    {
        y0 = pushUp (x * 2.0f);
        y1 = pushUp (0.0f);
    }

    /** 2 amostras sobreamostradas -> 1 amostra */
    inline float downsample (float x0, float x1) noexcept
    {
        pushDn (x0);
        const float y = convolve (dnBuf + dnPos);
        pushDn (x1);
        return y;
    }

private:
    float h[kTaps] {};
    float upBuf[2 * kTaps] {};
    float dnBuf[2 * kTaps] {};
    int upPos = 0, dnPos = 0;

    static double besselI0 (double x)
    {
        double sum = 1.0, term = 1.0;
        for (int k = 1; k < 50; ++k)
        {
            term *= (x / (2.0 * k)) * (x / (2.0 * k));
            sum += term;
            if (term < 1e-12 * sum) break;
        }
        return sum;
    }

    void design()
    {
        const double beta = 7.857;   // ~80 dB de rejeição
        const double c = (kTaps - 1) * 0.5;
        const double i0b = besselI0 (beta);
        double sum = 0.0;
        for (int n = 0; n < kTaps; ++n)
        {
            const double m = n - c;
            const double sinc = (std::fabs (m) < 1.0e-9) ? 0.5 : std::sin (kPi * 0.5 * m) / (kPi * m);
            const double r = m / c;
            const double w = besselI0 (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / i0b;
            h[n] = (float) (sinc * w);
            sum += h[n];
        }
        for (auto& v : h) v = (float) (v / sum);   // ganho DC = 1
    }

    inline float pushUp (float x) noexcept
    {
        upBuf[upPos] = upBuf[upPos + kTaps] = x;
        if (++upPos >= kTaps) upPos = 0;
        return convolve (upBuf + upPos);
    }
    inline void pushDn (float x) noexcept
    {
        dnBuf[dnPos] = dnBuf[dnPos + kTaps] = x;
        if (++dnPos >= kTaps) dnPos = 0;
    }
    inline float pushDnAndFilter (float x) noexcept
    {
        pushDn (x);
        return convolve (dnBuf + dnPos);
    }
    inline float convolve (const float* buf) const noexcept
    {
        // buf[0] = amostra mais antiga ... buf[kTaps-1] = mais recente (filtro simétrico)
        float acc = 0.0f;
        for (int n = 0; n < kTaps; ++n) acc += h[n] * buf[n];
        return acc;
    }
};
} // namespace aivp
