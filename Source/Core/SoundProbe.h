#pragma once
#include "SoundGenerator.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include "LayerAnalysis.h"
#include "Bench.h"
#include <deque>
#include <memory>
#include <atomic>

class FlipperProcessor;

namespace flipper
{
/** Lo que se midio en el audio de una nota de prueba, llevado a una escala orientativa de 0 a 1. */
struct SoundDna { std::array<float, 5> v {}; bool silent = false; };   // brillo, cuerpo, movimiento, textura, espacio

/**
    Copia de FLIPPER fuera del audio: renderiza un sonido en segundo plano, sin tocar el que
    esta sonando. Sirve para ESCUCHAR un preset sin cargarlo y para medir el SOUND DNA.
    Todo se pide y se recibe en el hilo de mensajes.
*/
class SoundProbe : private juce::Thread, private juce::AsyncUpdater
{
public:
    using Audio = std::shared_ptr<const juce::AudioBuffer<float>>;
    SoundProbe();
    ~SoundProbe() override;

    /** base = sonido completo actual; sound = lo que cambia (un preset puede no traer todo). */
    static Snapshot merge (const Snapshot& base, const Snapshot& sound);
    void listen (const Snapshot& full, double sampleRate, bool bass, std::function<void (Audio)>);
    void measure (int key, const Snapshot& full, std::function<void (SoundDna)>);   // un pedido nuevo con la misma clave reemplaza al anterior
    void layers (const Snapshot& full, int note, std::function<void (std::vector<Layer>)>);   // cada motor solo, medido contra el resto
    void waitForTest() { while (isBusy()) { juce::Thread::sleep (2); handleUpdateNowIfNeeded(); } }
    bool isBusy() const noexcept { return busy || ! queue.empty(); }

    static SoundDna analyse (const juce::AudioBuffer<float>&, double sampleRate, double noteOff);
    void renderNow (const Snapshot& full, juce::AudioBuffer<float>&, double sampleRate, const juce::MidiMessageSequence&);   // para pruebas

private:
    struct Job { int key = 0; Snapshot sound; double rate = 44100.0; bool bass = false; std::function<void (Audio)> onAudio; std::function<void (SoundDna)> onDna; std::shared_ptr<juce::AudioBuffer<float>> audio; SoundDna dna;
                 std::function<void (std::vector<Layer>)> onLayers; std::shared_ptr<Bench> bench; std::vector<Layer> found; int note = 48; };
    void run() override;
    void handleAsyncUpdate() override;
    void pump();
    void prepareTwin (const Snapshot&);
    void render (juce::AudioBuffer<float>&, double rate, const juce::MidiMessageSequence&);
    std::unique_ptr<FlipperProcessor> twin;
    std::deque<Job> queue; Job job; std::atomic<bool> busy { false };
};
}
