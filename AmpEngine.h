#pragma once

#include "Dsp.h"
#include <initializer_list>

namespace deepamp
{
struct AmpParams
{
    bool  lead = true;
    float gain = 6.0f;                                           // 0..10
    float bass = 5.0f, mid = 4.0f, treble = 6.0f, presence = 5.0f; // 0..10, 5 = neutral
    float tightHz = 100.0f;
    bool  boost = false;
    float bias = 4.0f, hardness = 5.0f;                          // 0..10
    float fizzHz = 10000.0f, interLowHz = 60.0f;
    float bassHz = 100.0f, midHz = 650.0f, trebleHz = 2800.0f, presHz = 5200.0f;
    float powerDrive = 2.0f;                                     // 0..10
};

// Der eigentliche Verstaerker. Laeuft im ueberabgetasteten Bereich (4x),
// damit die Verzerrung nicht aliast.
class AmpEngine
{
public:
    void prepare (double osRate) noexcept
    {
        for (auto* f : { &tight, &boostEq, &hp1, &lp1, &hp2, &lp2, &hp3, &cleanHp,
                         &bassEq, &midEq, &trebleEq, &presEq })
            f->prepare (osRate);

        for (auto* s : { &g1, &g2, &g3, &gClean, &trim })
            s->prepare (osRate, 15.0);

        initialised = false;
    }

    void reset() noexcept
    {
        for (auto* f : { &tight, &boostEq, &hp1, &lp1, &hp2, &lp2, &hp3, &cleanHp,
                         &bassEq, &midEq, &trebleEq, &presEq })
            f->reset();
    }

    void setParams (const AmpParams& p) noexcept
    {
        lead   = p.lead;
        bias1  = (double) p.bias * 0.035;
        bias2  = (double) p.bias * 0.020;
        clipK  = 1.5 + 0.7 * (double) p.hardness;
        powerK = 0.5 + 0.35 * (double) p.powerDrive;
        powerNorm = 1.0 / std::tanh (powerK);

        g1.setTarget     (dbToGain (8.0 + 2.2 * p.gain));
        g2.setTarget     (dbToGain (6.0 + 1.2 * p.gain));
        g3.setTarget     (dbToGain (6.0 + 0.8 * p.gain));
        gClean.setTarget (dbToGain (2.2 * p.gain));
        trim.setTarget   (dbToGain (p.lead ? leadTrimDb : cleanTrimDb));

        using T = Biquad::Type;
        tight.set    (T::highPass, p.tightHz, 0.7071);
        boostEq.set  (T::peak, 720.0, 0.8, p.boost ? 9.0 : 0.0);
        hp1.set      (T::highPass, p.interLowHz, 0.7071);
        lp1.set      (T::lowPass,  p.fizzHz, 0.7071);
        hp2.set      (T::highPass, p.interLowHz * 1.5, 0.7071);
        lp2.set      (T::lowPass,  p.fizzHz * 0.75, 0.7071);
        hp3.set      (T::highPass, p.interLowHz * 0.66, 0.7071);
        cleanHp.set  (T::highPass, 35.0, 0.7071);

        bassEq.set   (T::lowShelf,  p.bassHz,   0.7071, (p.bass   - 5.0) * 2.4);
        midEq.set    (T::peak,      p.midHz,    0.6,    (p.mid    - 5.0) * 2.4);
        trebleEq.set (T::highShelf, p.trebleHz, 0.7071, (p.treble - 5.0) * 2.4);
        presEq.set   (T::highShelf, p.presHz,   0.7071, (p.presence - 5.0) * 1.6);

        if (! initialised)
        {
            for (auto* s : { &g1, &g2, &g3, &gClean, &trim })
                s->snap (s->target);
            initialised = true;
        }
    }

    double process (double x) noexcept
    {
        const double a1 = g1.next(), a2 = g2.next(), a3 = g3.next();
        const double ac = gClean.next(), tr = trim.next();
        double y;

        if (lead)
        {
            y = tight.process (x);
            y = boostEq.process (y);

            y *= a1;                                   // Stufe 1
            y = tubeStage (y, bias1);
            y = lp1.process (hp1.process (y));

            y *= a2;                                   // Stufe 2
            y = tubeStage (y, bias2);
            y = lp2.process (hp2.process (y));

            y *= a3;                                   // Stufe 3 (haerter)
            y = hardStage (y, clipK);
            y = hp3.process (y);
        }
        else
        {
            y = cleanHp.process (x);
            y *= ac;
            y = std::tanh (y);
        }

        // Klangregelung
        y = bassEq.process (y);
        y = midEq.process (y);
        y = trebleEq.process (y);
        y = presEq.process (y);

        // Endstufe (sanfte Saettigung)
        y = std::tanh (powerK * y) * powerNorm;

        return y * tr;
    }

    // Pegelanpassung, per Messung im Test kalibriert
    double leadTrimDb  = -17.0;
    double cleanTrimDb = -5.0;

private:
    Biquad tight, boostEq, hp1, lp1, hp2, lp2, hp3, cleanHp, bassEq, midEq, trebleEq, presEq;
    Smoother g1, g2, g3, gClean, trim;
    bool lead = true, initialised = false;
    double bias1 = 0.14, bias2 = 0.08, clipK = 5.0, powerK = 1.2, powerNorm = 1.0;
};
} // namespace deepamp
