#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <vector>

// Compresor con detector enlazado en estéreo y rodilla suave
struct BandComp
{
    float env = 0.0f; // reducción actual en dB (>= 0)
    float process (float peak, float thr, float ratio, float knee, float att, float rel)
    {
        const float over = juce::Decibels::gainToDecibels (peak, -120.0f) - thr;
        float c = 0.0f;
        if (2.0f * over >= knee)       c = over * (1.0f - 1.0f / ratio);
        else if (2.0f * over > -knee)  c = (1.0f - 1.0f / ratio) * juce::square (over + knee * 0.5f) / (2.0f * knee);
        env += (c - env) * (c > env ? att : rel);
        return juce::Decibels::decibelsToGain (-env);
    }
};

// Limitador lookahead: mínimo deslizante + release + promedio móvil.
// Garantiza que la ganancia llegue al valor necesario antes de que salga el pico.
class Limiter
{
public:
    void prepare (int lookahead)
    {
        len = lookahead;
        for (auto& d : delay) d.assign ((size_t) len, 0.0f);
        qv.assign ((size_t) len, 1.0f);  qt.assign ((size_t) len, 0);
        avg.assign ((size_t) len, 1.0f);
        reset();
    }
    void reset()
    {
        for (auto& d : delay) std::fill (d.begin(), d.end(), 0.0f);
        std::fill (avg.begin(), avg.end(), 1.0f);
        sum = len; env = 1.0f; head = count = pos = 0; t = 0;
    }
    float process (float& l, float& r, float ceiling, float relCoef)
    {
        const float pk = juce::jmax (std::abs (l), std::abs (r));
        const float need = pk > ceiling ? ceiling / pk : 1.0f;
        while (count > 0 && qv[(size_t) ((head + count - 1) % len)] >= need) --count;
        if (count > 0 && qt[(size_t) head] <= t - len) { head = (head + 1) % len; --count; }
        const auto tail = (size_t) ((head + count) % len);
        qv[tail] = need; qt[tail] = t; ++count; ++t;
        const float m = qv[(size_t) head];
        env = m < env ? m : env + (m - env) * relCoef;
        sum += env - avg[(size_t) pos];
        avg[(size_t) pos] = env;
        const float g = (float) (sum / len);
        delay[0][(size_t) pos] = l; delay[1][(size_t) pos] = r;
        pos = (pos + 1) % len;   // la muestra más antigua: retardo len - 1
        l = juce::jlimit (-ceiling, ceiling, delay[0][(size_t) pos] * g);
        r = juce::jlimit (-ceiling, ceiling, delay[1][(size_t) pos] * g);
        return g;
    }
private:
    std::array<std::vector<float>, 2> delay;
    std::vector<float> qv, avg;
    std::vector<juce::int64> qt;
    int len = 1, head = 0, count = 0, pos = 0;
    juce::int64 t = 0;
    double sum = 1.0;
    float env = 1.0f;
};

// LUFS aproximado según ITU-R BS.1770 (corto plazo 3 s e integrado con gating)
class Loudness
{
public:
    void prepare (double sr)
    {
        using C = juce::dsp::IIR::ArrayCoefficients<float>;
        for (int ch = 0; ch < 2; ++ch)
        {
            *shelf[ch].coefficients = C::makeHighShelf (sr, 1681.97f, 0.7072f, 1.5849f);
            *hp[ch].coefficients = C::makeHighPass (sr, 38.14f, 0.5003f);
        }
        blockLen = (int) (sr * 0.1);
        reset();
    }
    void reset()
    {
        for (int ch = 0; ch < 2; ++ch) { shelf[ch].reset(); hp[ch].reset(); }
        ring.fill (0); histN.fill (0); histP.fill (0);
        acc = 0; n = idx = filled = 0; shortTerm = integrated = -70.0f;
    }
    void push (float l, float r)
    {
        const float a = hp[0].processSample (shelf[0].processSample (l));
        const float b = hp[1].processSample (shelf[1].processSample (r));
        acc += a * a + b * b;
        if (++n < blockLen) return;
        ring[(size_t) idx] = acc / n; acc = 0; n = 0;
        idx = (idx + 1) % 30; filled = juce::jmin (filled + 1, 30);
        shortTerm = lufs (mean (filled));
        if (filled < 4) return;
        const double m = mean (4);
        const float lm = lufs (m);
        if (lm <= -70.0f) return;
        const auto bin = (size_t) juce::jlimit (0, 799, (int) ((lm + 70.0f) * 10.0f));
        ++histN[bin]; histP[bin] += m;
        const float gate = lufs (total (0)) - 10.0f;
        integrated = lufs (total (juce::jlimit (0, 799, (int) ((gate + 70.0f) * 10.0f))));
    }
    float shortTerm = -70.0f, integrated = -70.0f;
private:
    static float lufs (double p) { return p > 1.0e-10 ? (float) (-0.691 + 10.0 * std::log10 (p)) : -70.0f; }
    double mean (int blocks) const
    {
        double s = 0;
        for (int i = 1; i <= blocks; ++i) s += ring[(size_t) ((idx - i + 30) % 30)];
        return s / blocks;
    }
    double total (int from) const
    {
        double p = 0; juce::int64 c = 0;
        for (int i = from; i < 800; ++i) { p += histP[(size_t) i]; c += histN[(size_t) i]; }
        return c > 0 ? p / (double) c : 0.0;
    }
    juce::dsp::IIR::Filter<float> shelf[2], hp[2];
    std::array<double, 30> ring {};
    std::array<juce::int64, 800> histN {};
    std::array<double, 800> histP {};
    double acc = 0;
    int blockLen = 4800, n = 0, idx = 0, filled = 0;
};
