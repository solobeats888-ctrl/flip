#include "SoundProbe.h"
#include "../PluginProcessor.h"
#include <juce_dsp/juce_dsp.h>

namespace flipper
{
using namespace juce;

SoundProbe::SoundProbe() : Thread ("FLIPPER probe") { startThread (Priority::low); }
SoundProbe::~SoundProbe() { signalThreadShouldExit(); notify(); stopThread (4000); cancelPendingUpdate(); }

Snapshot SoundProbe::merge (const Snapshot& base, const Snapshot& sound)
{
    std::map<String, float> m; bool mods = false;
    for (auto& [id, v] : sound) if (id == "@mods") mods = true;
    for (auto& [id, v] : base) if (! (mods && id.startsWith ("@mod|"))) m[id] = v;
    for (auto& [id, v] : sound) m[id] = v;
    return { m.begin(), m.end() };
}

void SoundProbe::listen (const Snapshot& s, double sr, bool bass, std::function<void (Audio)> cb)
{
    queue.erase (std::remove_if (queue.begin(), queue.end(), [] (const Job& j) { return j.onAudio != nullptr; }), queue.end());
    Job j; j.sound = s; j.rate = sr > 8000 ? sr : 44100.0; j.bass = bass; j.onAudio = std::move (cb); queue.push_front (std::move (j)); pump();
}
void SoundProbe::measure (int key, const Snapshot& s, std::function<void (SoundDna)> cb)
{
    queue.erase (std::remove_if (queue.begin(), queue.end(), [key] (const Job& j) { return j.onDna != nullptr && j.key == key; }), queue.end());
    Job j; j.key = key; j.sound = s; j.onDna = std::move (cb); queue.push_back (std::move (j)); pump();
}

void SoundProbe::layers (const Snapshot& s, int note, std::function<void (std::vector<Layer>)> cb)
{
    queue.erase (std::remove_if (queue.begin(), queue.end(), [] (const Job& j) { return j.onLayers != nullptr; }), queue.end());
    Job j; j.sound = s; j.note = note; j.onLayers = std::move (cb); j.bench = std::make_shared<Bench>(); queue.push_back (std::move (j)); pump();
}

void SoundProbe::prepareTwin (const Snapshot& s)
{
    if (twin == nullptr) twin = std::make_unique<FlipperProcessor>();
    SoundGenerator::apply (twin->state, s);
}
void SoundProbe::pump()
{
    if (busy || queue.empty()) return;
    job = std::move (queue.front()); queue.pop_front(); busy = true;
    if (! job.onLayers) prepareTwin (job.sound);
    notify();                       // el hilo solo toca la copia mientras busy = true
}

static MidiMessageSequence phrase (bool bass)
{
    MidiMessageSequence m; auto note = [&] (int n, double a, double b) { m.addEvent (MidiMessage::noteOn (1, n, (uint8) 100), a); m.addEvent (MidiMessage::noteOff (1, n), b); };
    if (bass) { note (36, 0.0, 0.45); note (36, 0.6, 0.8); note (39, 0.9, 1.2); note (31, 1.35, 2.4); }
    else      { note (60, 0.0, 0.32); note (63, 0.36, 0.68); note (67, 0.72, 1.04); note (48, 1.1, 2.4); note (60, 1.1, 2.4); note (63, 1.1, 2.4); note (67, 1.1, 2.4); }
    m.sort(); return m;
}
static MidiMessageSequence testNote() { MidiMessageSequence m; m.addEvent (MidiMessage::noteOn (1, 48, (uint8) 100), 0.0); m.addEvent (MidiMessage::noteOff (1, 48), 1.5); return m; }

void SoundProbe::render (AudioBuffer<float>& out, double sr, const MidiMessageSequence& seq)
{
    constexpr int B = 256; twin->setPlayConfigDetails (0, 2, sr, B); twin->prepareToPlay (sr, B);
    AudioBuffer<float> b (2, B); out.clear();
    for (int pos = 0; pos < out.getNumSamples() && ! threadShouldExit(); pos += B)
    {
        MidiBuffer m; for (auto* e : seq) { const int t = roundToInt (e->message.getTimeStamp() * sr); if (t >= pos && t < pos + B) m.addEvent (e->message, t - pos); }
        twin->processBlock (b, m); const int n = jmin (B, out.getNumSamples() - pos);
        for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, b, c, 0, n);
    }
}
void SoundProbe::renderNow (const Snapshot& s, AudioBuffer<float>& out, double sr, const MidiMessageSequence& seq) { prepareTwin (s); render (out, sr, seq); }

void SoundProbe::run()
{
    while (! threadShouldExit())
    {
        wait (-1); if (threadShouldExit()) return;
        if (! busy) continue;
        if (job.onLayers)
        {
            LayerAnalysis a; for (int e = 0; e < numEngines && ! threadShouldExit(); ++e) for (auto& [id, v] : job.sound) if (v > 0.5f && id == ids::engineOn (e)) { a.add (e, job.bench->solo (job.sound, e, job.note), Bench::rate, Bench::noteOff); break; }
            a.evaluate(); job.found = std::move (a.layers); if (threadShouldExit()) return; triggerAsyncUpdate(); continue;
        }
        job.audio = std::make_shared<AudioBuffer<float>> (2, roundToInt ((job.onAudio ? 3.4 : 2.3) * job.rate));
        render (*job.audio, job.rate, job.onAudio ? phrase (job.bass) : testNote());
        if (threadShouldExit()) return;
        if (job.onAudio) { const int n = jmin (job.audio->getNumSamples(), 2000); job.audio->applyGainRamp (job.audio->getNumSamples() - n, n, 1.0f, 0.0f); }
        else job.dna = analyse (*job.audio, job.rate, 1.5);
        triggerAsyncUpdate();
    }
}
void SoundProbe::handleAsyncUpdate()
{
    Job done = std::move (job); job = {}; busy = false; pump();
    if (done.onAudio) done.onAudio (done.audio); if (done.onDna) done.onDna (done.dna); if (done.onLayers) done.onLayers (done.found);
}

SoundDna SoundProbe::analyse (const AudioBuffer<float>& a, double sr, double off)
{
    SoundDna d; constexpr int order = 12, N = 1 << order, hop = N / 2; const int len = a.getNumSamples();
    juce::dsp::FFT fft (order); juce::dsp::WindowingFunction<float> win ((size_t) N, juce::dsp::WindowingFunction<float>::hann);
    std::vector<float> buf ((size_t) N * 2), avg ((size_t) N / 2, 0.0f), cents, levels; double mid = 0, side = 0, hold = 0, tail = 0; int nh = 0, nt = 0;
    for (int i = 0; i < len; ++i)
    {
        const double l = a.getSample (0, i), r = a.getSample (1, i), m = (l + r) * 0.5, s = (l - r) * 0.5, t = i / sr; mid += m * m; side += s * s;
        if (t > 0.1 && t < off) { hold += m * m + s * s; ++nh; } else if (t > off + 0.35) { tail += m * m + s * s; ++nt; }
    }
    if (nh == 0 || hold / nh < 1.0e-9) { d.silent = true; return d; }
    const float hz = (float) (sr / N);
    for (int p = 0; p + N <= (int) (off * sr); p += hop)
    {
        for (int i = 0; i < N; ++i) buf[(size_t) i] = (a.getSample (0, p + i) + a.getSample (1, p + i)) * 0.5f;
        std::fill (buf.begin() + N, buf.end(), 0.0f); win.multiplyWithWindowingTable (buf.data(), (size_t) N); fft.performFrequencyOnlyForwardTransform (buf.data(), true);
        double num = 0, den = 1.0e-12, pw = 1.0e-12;
        for (int k = 2; k < N / 2; ++k) { const float f = (float) k * hz, m = buf[(size_t) k]; if (f > 16000) break; num += m * std::log2 (f); den += m; pw += m * m; avg[(size_t) k] += m * m; }
        if (p > (int) (0.12 * sr)) { cents.push_back ((float) (num / den)); levels.push_back ((float) (10.0 * std::log10 (pw))); }
    }
    double low = 0, high = 0, all = 1.0e-12, num = 0, den = 1.0e-12;
    for (int k = 2; k < N / 2; ++k) { const float f = (float) k * hz; if (f > 16000) break; const double e = avg[(size_t) k], m = std::sqrt (e); all += e; if (f < 250) low += e; if (f > 300) high += e; num += m * std::log2 (f); den += m; }
    // planitud: cuanto hay entre los armonicos (ruido y grano), por bandas de media octava, pesando lo que se oye
    double flat = 0, nb = 0; for (float f = 300; f < 9000; f *= 1.414f) { double lg = 0, ar = 0; int n = 0; for (int k = (int) (f / hz); k < (int) (f * 1.414f / hz); ++k) { const double e = avg[(size_t) k] + 1.0e-9 * all; lg += std::log (e); ar += e; ++n; } if (n > 3) { const double w = std::sqrt (ar); flat += w * 10.0 * std::log10 (std::exp (lg / n) / (ar / n)); nb += w; } }
    // movimiento: variacion alrededor de su propia tendencia (una nota que solo se apaga no "se mueve")
    auto wobble = [] (const std::vector<float>& x) { const double n = (double) x.size(); if (n < 4) return 0.0; double sx = 0, sy = 0, sxx = 0, sxy = 0; for (size_t i = 0; i < x.size(); ++i) { sx += (double) i; sy += x[i]; sxx += (double) (i * i); sxy += (double) i * x[i]; } const double b = (n * sxy - sx * sy) / (n * sxx - sx * sx), c = (sy - b * sx) / n; double e = 0; for (size_t i = 0; i < x.size(); ++i) e += square (x[i] - c - b * (double) i); return std::sqrt (e / n); };
    auto to = [] (double x, double lo, double hi) { return (float) jlimit (0.0, 1.0, (x - lo) / (hi - lo)); };
    d.v[0] = to (num / den, std::log2 (180.0), std::log2 (4200.0));
    d.v[1] = to (10.0 * std::log10 (low / all + 1.0e-6), -18.0, 0.0);
    d.v[2] = jlimit (0.0f, 1.0f, std::sqrt (to (wobble (cents), 0.0, 0.7) * 0.5f + to (wobble (levels), 0.0, 6.0) * 0.5f));
    d.v[3] = to (nb > 0 ? flat / nb : -40.0, -22.0, -3.0) * to (10.0 * std::log10 (high / all + 1.0e-9), -45.0, -15.0);   // si casi no hay agudos, no se oye
    const double st = side / (mid + side + 1.0e-12), tl = nt > 0 ? 10.0 * std::log10 (tail / nt / (hold / nh) + 1.0e-7) : -70.0;
    d.v[4] = jlimit (0.0f, 1.0f, 0.5f * to (std::sqrt (st), 0.0, 0.7) + 0.5f * to (tl, -50.0, -6.0));
    return d;
}
}
