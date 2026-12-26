#pragma once
#include "SoundGenerator.h"
#include <juce_audio_basics/juce_audio_basics.h>
class FlipperProcessor;
namespace flipper
{
/** Banco de prueba: una copia nueva de FLIPPER para escuchar motores sueltos sin tocar el que suena.
    Cada banco arranca siempre igual, asi la misma semilla da siempre el mismo resultado. */
class Bench
{
public:
    Bench(); ~Bench();
    static constexpr double rate = 44100.0, noteOff = 0.95, length = 1.35;
    /** Solo ese motor, sin CHARACTER ni ESPACIO (asi las capas se pueden sumar). */
    juce::AudioBuffer<float> solo (const Snapshot& sound, int engine, int note);
private:
    std::unique_ptr<FlipperProcessor> twin;
};
}
