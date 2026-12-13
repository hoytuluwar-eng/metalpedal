#pragma once

#include <algorithm>
#include <cmath>

namespace deepamp
{
constexpr double kPi = 3.14159265358979323846;

inline double dbToGain (double db) noexcept { return std::pow (10.0, db * 0.05); }

//==============================================================================
// Biquad-Filter (RBJ Audio-EQ-Cookbook), intern in double-Praezision, damit auch
// sehr tiefe Grenzfrequenzen bei hoher (ueberabgetasteter) Samplerate sauber bleiben.
class Biquad
{
public:
    enum class Type { lowPass, highPass, peak, lowShelf, highShelf };

    void prepare (double sampleRate) noexcept { fs = sampleRate; valid = false; reset(); }
    void reset() noexcept { z1 = z2 = 0.0; }

    // Rechnet nur neu, wenn sich ein Wert wirklich geaendert hat.
    void set (Type t, double freq, double q = 0.70710678, double gainDb = 0.0) noexcept
    {
        if (valid && t == type && freq == lastFreq && q == lastQ && gainDb == lastGain)
            return;

        valid = true; type = t; lastFreq = freq; lastQ = q; lastGain = gainDb;

        const double f     = std::clamp (freq, 5.0, fs * 0.45);
        const double w0    = 2.0 * kPi * f / fs;
        const double cosw  = std::cos (w0);
        const double sinw  = std::sin (w0);
        const double A     = std::pow (10.0, gainDb / 40.0);
        const double alpha = sinw / (2.0 * q);
        const double beta  = 2.0 * std::sqrt (A) * alpha;

        double nb0 = 1, nb1 = 0, nb2 = 0, na0 = 1, na1 = 0, na2 = 0;

        switch (t)
        {
            case Type::lowPass:
                nb0 = (1.0 - cosw) * 0.5; nb1 = 1.0 - cosw; nb2 = nb0;
                na0 = 1.0 + alpha; na1 = -2.0 * cosw; na2 = 1.0 - alpha;
                break;
            case Type::highPass:
                nb0 = (1.0 + cosw) * 0.5; nb1 = -(1.0 + cosw); nb2 = nb0;
                na0 = 1.0 + alpha; na1 = -2.0 * cosw; na2 = 1.0 - alpha;
                break;
            case Type::peak:
                nb0 = 1.0 + alpha * A; nb1 = -2.0 * cosw; nb2 = 1.0 - alpha * A;
                na0 = 1.0 + alpha / A; na1 = -2.0 * cosw; na2 = 1.0 - alpha / A;
                break;
            case Type::lowShelf:
                nb0 = A * ((A + 1.0) - (A - 1.0) * cosw + beta);
                nb1 = 2.0 * A * ((A - 1.0) - (A + 1.0) * cosw);
                nb2 = A * ((A + 1.0) - (A - 1.0) * cosw - beta);
                na0 = (A + 1.0) + (A - 1.0) * cosw + beta;
                na1 = -2.0 * ((A - 1.0) + (A + 1.0) * cosw);
                na2 = (A + 1.0) + (A - 1.0) * cosw - beta;
                break;
            case Type::highShelf:
                nb0 = A * ((A + 1.0) + (A - 1.0) * cosw + beta);
                nb1 = -2.0 * A * ((A - 1.0) + (A + 1.0) * cosw);
                nb2 = A * ((A + 1.0) + (A - 1.0) * cosw - beta);
                na0 = (A + 1.0) - (A - 1.0) * cosw + beta;
                na1 = 2.0 * ((A - 1.0) - (A + 1.0) * cosw);
                na2 = (A + 1.0) - (A - 1.0) * cosw - beta;
                break;
        }

        const double inv = 1.0 / na0;
        b0 = nb0 * inv; b1 = nb1 * inv; b2 = nb2 * inv;
        a1 = na1 * inv; a2 = na2 * inv;
    }

    double process (double x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

private:
    static bool same (double a, double b) noexcept { return std::abs (a - b) < 1.0e-12; }

    double fs = 44100.0;
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1 = 0, z2 = 0;
    Type type = Type::lowPass;
    double lastFreq = 0, lastQ = 0, lastGain = 0;
    bool valid = false;
};

//==============================================================================
// Einfacher Parameter-Glaetter (Einpol-Filter), verhindert Knackser bei Reglerbewegungen.
struct Smoother
{
    void prepare (double sampleRate, double ms) noexcept
    {
        coef = 1.0 - std::exp (-1.0 / (0.001 * ms * sampleRate));
    }
    void snap (double v) noexcept   { cur = target = v; }
    void setTarget (double v) noexcept { target = v; }
    double next() noexcept          { cur += (target - cur) * coef; return cur; }

    double cur = 0.0, target = 0.0, coef = 0.01;
};

//==============================================================================
// Noise Gate. Der Detektor ist bewusst traege (35 ms) und hat 4 dB Hysterese,
// damit sehr tiefe Saiten (H1, F#1 ...) nicht zwischen den Wellenbergen
// "zerhackt" werden.
class NoiseGate
{
public:
    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        detCoef = std::exp (-1.0 / (0.035 * fs));
        atkCoef = 1.0 - std::exp (-1.0 / (0.001 * fs));
        reset();
        setParams (true, -55.0f, 80.0f);
    }

    void reset() noexcept { env = 0.0; gain = 1.0; open = true; }

    void setParams (bool isOn, float thresholdDb, float releaseMs) noexcept
    {
        enabled  = isOn;
        openThr  = dbToGain (thresholdDb);
        closeThr = dbToGain (thresholdDb - 4.0);
        relCoef  = std::exp (-1.0 / (0.001 * (double) releaseMs * fs));
    }

    float process (float x) noexcept
    {
        if (! enabled)
        {
            gain = 1.0;
            return x;
        }

        const double a = std::abs ((double) x);
        env = std::max (a, env * detCoef);

        if (open) { if (env < closeThr) open = false; }
        else if (env > openThr)         open = true;

        if (open) gain += (1.0 - gain) * atkCoef;
        else      gain *= relCoef;

        return (float) ((double) x * gain);
    }

private:
    double fs = 44100.0, env = 0.0, gain = 1.0;
    double detCoef = 0.999, atkCoef = 0.02, relCoef = 0.999;
    double openThr = 0.001, closeThr = 0.0005;
    bool open = true, enabled = true;
};

//==============================================================================
// Kennlinien
inline double tubeStage (double x, double bias) noexcept
{
    return std::tanh (x + bias) - std::tanh (bias);   // leicht asymmetrisch -> gerade Obertoene
}

inline double hardStage (double x, double k) noexcept
{
    // x / (1 + |x|^k)^(1/k): k klein = weiches Knie, k gross = fast Hard-Clipping
    return x / std::pow (1.0 + std::pow (std::abs (x), k), 1.0 / k);
}
} // namespace deepamp
