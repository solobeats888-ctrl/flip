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
        s.push_back ({ "@v2", m->legacy.load() ? 0.0f : 1.0f });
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
        if (id == "@v2") { if (auto* m = ModMatrix::forState (state)) m->legacy.store (value < 0.5f); continue; }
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

static bool routeOf (const String& id, const String& pre) { return id.startsWith ("@mod|") && id.fromLastOccurrenceOf ("|", false, false).startsWith (pre); }

Snapshot SoundGenerator::withEngine (const Snapshot& cur, const Snapshot& other, int e)
{
    const String pre = String (engines()[(size_t) e].id) + "_"; std::map<String, float> m; bool lfo[2] = { false, false };
    for (auto& [id, v] : cur) if (! routeOf (id, pre)) { m[id] = v; for (int l = 0; l < 2; ++l) lfo[l] |= id.startsWith ("@mod|" + String (ModMatrix::lfo1 + l) + "|"); }
    for (auto& [id, v] : other) if (id.startsWith (pre) || routeOf (id, pre)) m[id] = v;
    // si el motor trae un LFO que aca nadie usaba, viene con su velocidad y su forma
    for (int l = 0; l < 2; ++l)
    {
        bool brings = false; for (auto& [id, v] : other) brings |= routeOf (id, pre) && id.startsWith ("@mod|" + String (ModMatrix::lfo1 + l) + "|");
        if (brings && ! lfo[l]) for (auto& [id, v] : other) if (id.startsWith ("lfo" + String (l + 1) + "_")) m[id] = v;
    }
    m[ids::engineOn (e)] = 1.0f; m["@mods"] = 1.0f; m["@v2"] = 1.0f; return { m.begin(), m.end() };
}
Snapshot SoundGenerator::onlyEngine (Snapshot s, int e)
{
    const String pre = String (engines()[(size_t) e].id) + "_";
    s.erase (std::remove_if (s.begin(), s.end(), [&] (const auto& kv) { if (! kv.first.startsWith ("@mod|")) return false; for (int k = 0; k < numEngines; ++k) if (k != e && routeOf (kv.first, String (engines()[(size_t) k].id) + "_")) return true; return false; }), s.end());
    for (auto& [id, v] : s) for (int k = 0; k < numEngines; ++k) if (id == ids::engineOn (k)) v = k == e ? 1.0f : 0.0f; return s;
}
bool SoundGenerator::sameEngine (const std::map<String, float>& cur, const Snapshot& other, int e)
{
    const String pre = String (engines()[(size_t) e].id) + "_"; bool any = false;
    for (auto& [id, v] : other) { if (! id.startsWith (pre) || id == ids::engineOn (e) || id == ids::engineLevel (e)) continue; auto it = cur.find (id); if (it == cur.end() || std::abs (it->second - v) > 0.002f) return false; any = true; }
    return any;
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
