#pragma once

#include <chowdsp_wdf/chowdsp_wdf.h>

namespace wdft = chowdsp::wdft;

// One RC-shunt / antiparallel-diode-pair WDF clipping cell: a resistive
// voltage source (the input, optionally DC-biased) in series with a
// drive-controlled resistor, shunted by a capacitor (sets the corner
// frequency), clipped by a closed-form (Lambert-W) diode pair. This is the
// core nonlinearity shared by the Tube Screamer/Blues Driver op-amp clipper
// and, cascaded twice, the Fuzz Face approximation.
struct DiodeClipperStage
{
    wdft::ResistiveVoltageSourceT<float> Vs;
    wdft::ResistorT<float> R1 { 4700.0f };
    wdft::CapacitorT<float> C1 { 47.0e-9f, 44100.0f };
    wdft::WDFSeriesT<float, decltype (Vs), decltype (R1)> S1 { Vs, R1 };
    wdft::WDFParallelT<float, decltype (S1), decltype (C1)> P1 { S1, C1 };
    wdft::PolarityInverterT<float, decltype (P1)> I1 { P1 };
    wdft::DiodePairT<float, decltype (I1)> dp { I1, 1.0e-6f, 0.02585f, 1.0f };

    float dcBias = 0.0f;

    void prepare (double sampleRate)
    {
        C1.prepare ((float) sampleRate);
        reset();
    }

    void reset()
    {
        C1.reset();
    }

    void setDiodeParameters (float Is, float Vt, float nDiodes = 1.0f)
    {
        dp.setDiodeParameters (Is, Vt, nDiodes);
    }

    void setParameters (float clipResistance, float shuntCapacitance, float biasVoltage)
    {
        R1.setResistanceValue (clipResistance);
        C1.setCapacitanceValue (shuntCapacitance);
        dcBias = biasVoltage;
    }

    float process (float x)
    {
        Vs.setVoltage (x + dcBias);
        dp.incident (P1.reflected());
        const float outputVoltage = wdft::voltage<float> (C1);
        P1.incident (dp.reflected());
        return outputVoltage - dcBias;
    }
};
