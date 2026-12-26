#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <vector>

namespace flipper
{
/** Funcion de un motor dentro de un sonido hibrido. */
enum class Role : char { none = 0, body = 'C', sub = 'S', attack = 'A', harmonics = 'H', texture = 'T', movement = 'M', air = 'I', character = 'P' };

struct Layer
{
    int engine = 0;
    float loud = -100.0f;        // volumen (dB, con ponderacion de oido)
    float gain = 1.0f;           // para probar otros niveles sin volver a renderizar
    float low = 0, bright = 0, noise = 0, motion = 0, sustain = 0;   // graves 0..1, centro en octavas, ruido 0..1, movimiento 0..1, nivel sostenido 0..1
    float adds = 0;              // cuantos dB cambia el sonido donde esta capa manda, si se la saca
    int bandsWon = 0;            // zonas (banda x tramo) donde se la escucha por encima del resto
    Role role = Role::none;
};

/** Mide cada motor solo y lo compara con el resto: que aporta, que tapa y que funcion cumple. */
struct LayerAnalysis
{
    static constexpr int bands = 24, parts = 3;
    using Print = std::array<float, (size_t) (bands * parts)>;     // energia por banda en golpe / nota / cola

    std::vector<Layer> layers;
    std::vector<Print> prints;
    std::vector<juce::AudioBuffer<float>> audio;
    double rate = 44100.0;

    void add (int engine, juce::AudioBuffer<float> solo, double sampleRate, double noteOff);
    void removeLast();
    void setGain (int layer, float g) { layers[(size_t) layer].gain = g; }
    void evaluate();                                                // completa adds, bandsWon y role
    /** dB que se pierden abajo de 200 Hz por fase entre dos capas (0 = nada, negativo = cancelan). */
    float lowPhase (int a, int b) const;
    float peak() const;
    float loudness() const;                                         // de la suma

    static juce::String roleName (Role);                            // CUERPO, SUB... (traducido)
    static juce::String roleHelp (Role);
};
}
