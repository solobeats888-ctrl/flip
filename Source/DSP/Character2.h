#pragma once
#include <juce_dsp/juce_dsp.h>

namespace flipper::dsp
{
/**
    CHARACTER de la V2: cambia el color y no el volumen.
    LIMPIO no toca nada. CALIDO: valvula suave (armonicos pares, agudos redondeados). SUCIO: saturacion con cuerpo.
    ROTO: la onda se pliega sobre si misma. Trabaja a 2x para no ensuciar con aliasing, y la salida sigue
    el volumen de la entrada, asi se escucha el cambio de timbre y no una perilla de volumen.
*/
class Character2
{
public:
    void prepare (double rate) { sr = (float) rate; os.reset(); os.initProcessing (block); zero(); active.reset (rate, 0.02); active.setCurrentAndTargetValue (0.0f); amount.reset (rate, 0.03); amount.setCurrentAndTargetValue (0.0f); }

    void process (float* l, float* r, int n, float c)
    {
        amount.setTargetValue (c); active.setTargetValue (c > 0.002f ? 1.0f : 0.0f);
        if (! active.isSmoothing() && active.getTargetValue() == 0.0f) { amount.setCurrentAndTargetValue (c); if (! idle) { zero(); idle = true; } return; }
        idle = false;
        for (int p = 0; p < n; p += block) run (l + p, r + p, juce::jmin (block, n - p));
    }

private:
    static constexpr int block = 256;
    static float ramp (float x, float a, float b) { const float t = juce::jlimit (0.0f, 1.0f, (x - a) / (b - a)); return t * t * (3.0f - 2.0f * t); }
    void zero() { os.reset(); for (auto& c : ch) c = {}; pin = pout = 1.0e-7f; }

    void run (float* l, float* r, int n)
    {
        float* io[2] = { l, r }; std::array<std::array<float, block>, 2> dry; for (int c = 0; c < 2; ++c) std::copy (io[c], io[c] + n, dry[(size_t) c].begin());
        const float c = amount.skip (n), warm = ramp (c, 0.0f, 0.45f), dirt = ramp (c, 0.4f, 0.78f), broken = ramp (c, 0.72f, 1.0f);
        const float drive = 1.0f + 2.6f * warm + 6.0f * dirt, bias = 0.22f * warm * (1.0f - 0.5f * broken), tb = std::tanh (bias), fold = 1.3f + 1.3f * broken, scale = 1.0f / std::pow (drive, 0.7f);
        juce::dsp::AudioBlock<float> in (io, 2, (size_t) n); auto up = os.processSamplesUp (in);
        const float blend = ramp (c, 0.0f, 0.08f);
        for (size_t k = 0; k < 2; ++k)
        {
            auto* x = up.getChannelPointer (k);
            for (size_t i = 0; i < up.getNumSamples(); ++i)
            {
                float y = std::tanh (x[i] * drive + bias) - tb;
                if (broken > 0.0f) y += 0.35f * broken * (std::sin (y * fold * juce::MathConstants<float>::halfPi) - y);
                x[i] += blend * (y * scale - x[i]);
            }
        }
        os.processSamplesDown (in);

        const float fc = juce::jmin (0.45f * sr, 19000.0f * std::pow (0.6f, warm) * std::pow (0.72f, dirt) * std::pow (0.7f, broken)), a = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * fc / sr);
        const float loC = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 260.0f / sr), lowC = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 120.0f / sr), dcC = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 8.0f / sr), hiC = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 1400.0f / sr), det = 1.0f - std::exp (-1.0f / (0.05f * sr));
        const float keep = 0.7f * dirt;                                       // que un 808 no pierda el piso al ensuciarlo
        for (int i = 0; i < n; ++i)
        {
            float e0 = 0, e1 = 0, out[2];
            for (size_t k = 0; k < 2; ++k)
            {
                auto& z = ch[k]; const float d = dry[k][(size_t) i]; float y = io[k][i]; z.dc += (y - z.dc) * dcC; y -= z.dc;
                z.p1 += (y - z.p1) * a; y += warm * (z.p1 - y); out[k] = y;
                z.h0 += (d - z.h0) * hiC; z.h1 += (y - z.h1) * hiC;           // el oido pesa mas los agudos: se compara con ese peso
                z.w0 += (d - z.w0) * loC; z.w1 += (y - z.w1) * loC;
                e0 += juce::square (2.0f * d - z.h0 - 0.85f * z.w0); e1 += juce::square (2.0f * y - z.h1 - 0.85f * z.w1);
            }
            pin += (e0 + 1.0e-7f - pin) * det; pout += (e1 + 1.0e-7f - pout) * det;
            const float g = juce::jlimit (0.05f, 6.0f, std::sqrt (pin / pout)), m = active.getNextValue();
            for (size_t k = 0; k < 2; ++k)
            {
                auto& z = ch[k]; const float d = dry[k][(size_t) i]; float y = out[k] * g; z.l0 += (d - z.l0) * lowC; z.l1 += (y - z.l1) * lowC;
                y += keep * (z.l0 - z.l1); io[k][i] = d + m * (y - d);
            }
        }
    }

    struct State { float dc = 0, p1 = 0, h0 = 0, h1 = 0, w0 = 0, w1 = 0, l0 = 0, l1 = 0; };
    std::array<State, 2> ch; float sr = 44100.0f, pin = 1.0e-7f, pout = 1.0e-7f; bool idle = true;
    juce::dsp::Oversampling<float> os { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true };
    juce::SmoothedValue<float> active, amount;
};
}
