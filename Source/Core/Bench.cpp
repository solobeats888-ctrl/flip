#include "Bench.h"
#include "../PluginProcessor.h"
namespace flipper
{
using namespace juce;
Bench::Bench() : twin (std::make_unique<FlipperProcessor>()) {}
Bench::~Bench() = default;
AudioBuffer<float> Bench::solo (const Snapshot& s, int engine, int note)
{
    SoundGenerator::apply (twin->state, s); auto set = [this] (const String& id, float v) { if (auto* p = twin->state.getParameter (id)) p->setValueNotifyingHost (v); };
    for (int e = 0; e < numEngines; ++e) set (ids::engineOn (e), e == engine ? 1.0f : 0.0f);
    set ("fx_character", 0); set ("fx_space", 0); set ("arp_on", 0);
    constexpr int B = 256; twin->setPlayConfigDetails (0, 2, rate, B); twin->prepareToPlay (rate, B); AudioBuffer<float> out (2, (int) (length * rate)), b (2, B); out.clear(); const int off = (int) (noteOff * rate);
    for (int pos = 0; pos < out.getNumSamples(); pos += B)
    {
        MidiBuffer m; if (pos == 0) m.addEvent (MidiMessage::noteOn (1, note, (uint8) 100), 0); if (off >= pos && off < pos + B) m.addEvent (MidiMessage::noteOff (1, note), off - pos);
        twin->processBlock (b, m); const int n = jmin (B, out.getNumSamples() - pos); for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, b, c, 0, n);
    }
    return out;
}
}
