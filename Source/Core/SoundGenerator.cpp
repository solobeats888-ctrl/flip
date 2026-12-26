#include "SoundGenerator.h"
#include "Modulation.h"

namespace flipper
{
using namespace juce;

const StringArray& SoundGenerator::styleNames()
{
    static const StringArray names { "OSCURO", "BRILLANTE", "AMBIENTE", "AGRESIVO", "LO-FI" };
    return names;
}

const StringArray& SoundGenerator::modeNames()
{
    static const StringArray names { String::fromUTF8 ("CLÁSICO"), "ESTILO", String::fromUTF8 ("HÍBRIDO") };
    return names;
}

Snapshot SoundGenerator::capture (const AudioProcessorValueTreeState& state)
{
    // todos los parametros del instrumento (mezcla, macros, CHARACTER y cada motor)
    Snapshot s;
    for (auto* p : state.processor.getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*> (p))
            if (rp->getParameterID() != ids::fxBypass)          // SONIDO LIMPIO es una forma de escuchar, no parte del sonido
                s.push_back ({ rp->getParameterID(), rp->getValue() });

    // modulaciones: "@mods" marca que el sonido trae sus rutas (aunque sean cero)
    if (auto* m = ModMatrix::forState (state))
    {
        s.push_back ({ "@mods", 1.0f });
        for (auto& r : m->routes())
            s.push_back ({ "@mod|" + String (r.source) + "|" + r.param, r.depth });
    }
    return s;
}

void SoundGenerator::apply (AudioProcessorValueTreeState& state, const Snapshot& snapshot)
{
    bool hasMods = false;
    StringArray mods;
    for (const auto& [id, value] : snapshot)
    {
        if (id == "@mods") { hasMods = true; continue; }
        if (id.startsWith ("@mod|"))
        {
            auto parts = StringArray::fromTokens (id, "|", "");
            if (parts.size() == 3) mods.add (parts[1] + ":" + parts[2] + ":" + String (value, 4));
            continue;
        }
        if (auto* p = state.getParameter (id))
        {
            if (std::abs (p->getValue() - value) < 1.0e-6f) continue;
            p->beginChangeGesture();
            p->setValueNotifyingHost (value);
            p->endChangeGesture();
        }
    }
    if (hasMods)
        if (auto* m = ModMatrix::forState (state)) m->fromString (mods.joinIntoString (";"));
}

String SoundGenerator::groupOf (const String& id)
{
    String n;
    for (int e = 0; e < numEngines && n.isEmpty(); ++e)
    {
        const String pre = String (engines()[(size_t) e].id) + "_";
        if (id.startsWith (pre)) n = id.substring (pre.length());
    }
    if (n.isEmpty() || n == "on" || n == "level") return {};           // la mezcla no es de ningun grupo
    auto has = [&] (std::initializer_list<const char*> l) { for (auto* t : l) if (n.contains (t)) return true; return false; };
    auto is  = [&] (std::initializer_list<const char*> l) { for (auto* t : l) if (n == t) return true; return false; };
    const bool cable = n.length() > 3 && n[0] == 'c' && n[1] >= '1' && n[1] <= '4' && n[2] == '_';
    if (cable || n.startsWith ("lfo_") || n.startsWith ("pm_") || n.startsWith ("at_") || n.startsWith ("pin_") || n.startsWith ("depth_")
        || n.startsWith ("joy_") || is ({ "sh_rate", "pwm_src", "vco3_lfrate", "ribbon" })) return "mod";
    if (has ({ "attack", "decay", "sustain", "release" }) || n.startsWith ("env_") && n != "env_amt" && n != "env_filter" || n == "vca_mode") return "env";
    if (has ({ "cutoff", "emphasis", "contour", "fenv", "hpf", "lpf" }) || n == "res" || n.endsWith ("_res")
        || is ({ "kbd", "slope", "env_amt", "env_filter", "filter_mode", "vel_filter", "drive" })) return "filter";
    return "osc";
}

bool SoundGenerator::isLocked (const String& id, const std::set<String>& locks)
{
    if (locks.empty()) return false;
    if (locks.count ("p:" + id) > 0) return true;
    if (id == ids::character) return locks.count ("character") > 0;
    if (id.startsWith ("macro_")) return locks.count ("macros") > 0;
    const auto g = groupOf (id);
    if (g.isNotEmpty() && locks.count ("g:" + g) > 0) return true;
    for (int e = 0; e < numEngines; ++e)
        if (id.startsWith (String (engines()[(size_t) e].id) + "_"))
            return locks.count (engines()[(size_t) e].id) > 0;
    return false;
}

Snapshot SoundGenerator::onlyGroups (Snapshot s, const std::set<String>& groups)
{
    if (! groups.empty())
        s.erase (std::remove_if (s.begin(), s.end(), [&] (const auto& kv) { return groups.count (groupOf (kv.first)) == 0; }), s.end());
    return s;
}

Snapshot SoundGenerator::withoutLocked (Snapshot s, const std::set<String>& locks)
{
    if (locks.empty()) return s;
    s.erase (std::remove_if (s.begin(), s.end(), [&] (const auto& kv) { return isLocked (kv.first, locks); }), s.end());
    return s;
}

bool SoundGenerator::equal (const Snapshot& a, const Snapshot& b)
{
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (a[i].first != b[i].first || std::abs (a[i].second - b[i].second) > 1.0e-4f) return false;
    return true;
}

std::set<String> SoundGenerator::parseLocks (const String& text)
{
    std::set<String> out;
    for (auto& t : StringArray::fromTokens (text, ",", "")) if (t.isNotEmpty()) out.insert (t);
    return out;
}

String SoundGenerator::joinLocks (const std::set<String>& locks)
{
    StringArray a; for (auto& l : locks) a.add (l);
    return a.joinIntoString (",");
}
}
