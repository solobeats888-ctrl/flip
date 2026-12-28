#include "SoundGenerator.h"
#include "FactoryPresets.h"
#include "LayerAnalysis.h"
#include "Bench.h"
#include "Modulation.h"

/**
    Generador de la V2. Sigue siendo azar con semilla, pero cada decision tiene un criterio:
    - cada motor parte de familias de sonidos que ya se probaron (oscilador de uno, filtro de otro,
      envolvente de un tercero) y despues mueve cada perilla dentro de lo que es musical para ella;
    - HIBRIDO elige funciones (cuerpo, sub, ataque...) y no motores sueltos. Arranca con dos capas y
      suma la tercera o la cuarta solo si al medir el audio aporta algo que no estaba.
*/
namespace flipper
{
using namespace juce;
namespace
{
using Map = std::map<String, float>;
float inRange (Random& r, float lo, float hi) { return lo + r.nextFloat() * (hi - lo); }
float bell (Random& r) { return r.nextFloat() + r.nextFloat() - 1.0f; }                      // -1..1, el centro es mas probable
bool chance (Random& r, float p) { return r.nextFloat() < p; }
const char* pick (Random& r, std::initializer_list<const char*> l) { return *(l.begin() + r.nextInt ((int) l.size())); }
String prefixOf (int e) { return String (engines()[(size_t) e].id) + "_"; }

// macros: cuerpo, brillo, movimiento, textura, anchura, espacio, ataque, liberacion
struct Style { std::array<std::pair<float, float>, numMacros> macro; std::pair<float, float> character; std::vector<int> engines; const char* families; char trait; };
const std::vector<Style>& styles()
{
    // motores: 0 minimoog, 1 prophet5, 2 jupiter8, 3 juno, 4 cs80, 5 dx7, 6 m1, 7 arp2600, 8 vcs3
    static const std::vector<Style> list {
        { {{ {.5f,.8f},{.2f,.42f},{0,.45f},{0,.35f},{.3f,.7f},{.1f,.5f},{.45f,.6f},{.45f,.7f} }}, { .1f, .55f }, { 0, 7, 4, 8, 1 }, "BBDDTKRX", 'o' },        // OSCURO
        { {{ {.35f,.55f},{.55f,.78f},{0,.4f},{0,.15f},{.5f,1},{.1f,.45f},{.4f,.5f},{.4f,.6f} }}, { 0, .3f }, { 5, 3, 2, 1, 6 }, "LPPKKSDR", 'b' },             // BRILLANTE
        { {{ {.35f,.6f},{.35f,.6f},{.25f,.7f},{.05f,.4f},{.6f,1},{.5f,.9f},{.5f,.72f},{.55f,.8f} }}, { 0, .3f }, { 4, 2, 6, 8, 1, 3 }, "DDDTTSK", 0 },        // AMBIENTE
        { {{ {.55f,.85f},{.5f,.75f},{0,.5f},{.05f,.45f},{.2f,.6f},{0,.2f},{.38f,.5f},{.35f,.55f} }}, { .5f, .95f }, { 0, 1, 5, 7, 3, 8 }, "BBLLRXK", 0 },     // AGRESIVO
        { {{ {.45f,.7f},{.25f,.45f},{.2f,.55f},{.35f,.7f},{.1f,.4f},{.1f,.4f},{.45f,.55f},{.4f,.6f} }}, { .35f, .75f }, { 6, 3, 8, 5, 0 }, "KKKPDLB", 'o' },   // LO-FI
    };
    return list;
}

//============================================================================== un motor
struct Voice { int engine = 0; char family = 'L'; Map v; };

/** Mueve un parametro lo justo para su tipo: la afinacion casi nada, el filtro bastante, los tiempos en proporcion. */
float nudge (Random& r, const RangedAudioParameter& p, const String& n, float v, float amount)
{
    auto has = [&n] (std::initializer_list<const char*> l) { for (auto* t : l) if (n.contains (t)) return true; return false; };
    auto move = [&] (float s) { return jlimit (0.0f, 1.0f, v + bell (r) * s * amount); };
    if (dynamic_cast<const AudioParameterChoice*> (&p) != nullptr || dynamic_cast<const AudioParameterInt*> (&p) != nullptr || dynamic_cast<const AudioParameterBool*> (&p) != nullptr)
    {
        const bool wave = n.contains ("wave") && ! n.startsWith ("lfo");
        return wave && chance (r, 0.10f * amount) ? r.nextFloat() : v;
    }
    if (n == "ribbon" || n.startsWith ("joy")) return v;
    if (has ({ "tune", "fine", "detune" })) return n.contains ("uni_") ? move (0.2f) : move (0.004f);
    const float zero = p.convertTo0to1 (jlimit (p.getNormalisableRange().start, p.getNormalisableRange().end, 0.0f));
    const bool off = std::abs (v - zero) < 1.0e-4f && ! has ({ "attack", "decay", "release", "cutoff", "lpf", "hpf", "rate", "glide", "porta", "env_on", "env_off" });
    if (off)                                                                              // lo que esta en cero suele estarlo a proposito
    {
        if (has ({ "noise" }) || n == "ring" || n == "sync" || has ({ "sustain", "level", "mix" })) return v;
        if ((n.startsWith ("lfo_") && ! has ({ "rate", "delay", "wave" })) && chance (r, 0.14f * amount)) return jlimit (0.0f, 1.0f, v + (has ({ "pitch", "dco", "vco", "freq" }) ? inRange (r, 0.01f, 0.05f) : inRange (r, 0.05f, 0.25f)));
        return v;
    }
    if (n == "cutoff" || n.endsWith ("lpf")) return move (0.13f);
    if (n.endsWith ("hpf"))                  return move (0.05f);
    if (n == "res" || n.endsWith ("_res") || n == "emphasis") return v > 0.8f ? v : jmin (0.8f, move (0.18f));
    if (has ({ "attack", "glide", "porta" }))  return move (0.05f);
    if (has ({ "decay", "release", "env_on", "env_off" })) return move (0.09f);
    if (has ({ "sustain" }))                 return move (0.15f);
    if (n.startsWith ("op"))                 return move (0.10f);
    if (has ({ "rate" }))                    return move (0.12f);
    if (has ({ "depth_pitch", "lfo_pitch", "lfo_dco", "lfo_vco", "lfo_freq", "pm_" })) return move (0.04f);
    if (n.startsWith ("c") && n.contains ("_amt")) return jlimit (0.0f, 1.0f, 0.5f + (v - 0.5f) * (1.0f + bell (r) * 0.3f * amount));
    return move (0.17f);
}

/** Cruza tres sonidos de la misma familia y motor (oscilador, filtro, envolvente) y mueve el resultado. */
Voice breed (Random& r, const AudioProcessorValueTreeState& state, int e, char family, char trait, float amount)
{
    Voice out; out.engine = e; out.family = family; std::vector<const PresetManager::Preset*> c, all;
    for (auto& p : factoryPresets (state))
    {
        int on = 0; for (bool b : p.engineOn) on += b; if (on != 1 || ! p.engineOn[(size_t) e]) continue; all.push_back (&p);
        if (p.family == family && (trait == 0 || p.traits.containsChar (trait))) c.push_back (&p);
    }
    if (c.empty()) for (auto* p : all) if (p->family == family) c.push_back (p);
    if (c.empty()) c = all;
    auto any = [&] { return c[(size_t) r.nextInt ((int) c.size())]; };
    const auto* a = any(); const auto* b = chance (r, 0.7f) ? any() : a; const auto* d = chance (r, 0.7f) ? any() : a; const String pre = prefixOf (e);
    auto val = [] (const PresetManager::Preset& p, const String& id) { for (auto& kv : p.values) if (kv.first == id) return kv.second; return 0.0f; };
    if (e == 5 && std::abs (val (*a, "dx7_algorithm") - val (*d, "dx7_algorithm")) > 0.001f) d = a;     // en FM la envolvente depende de quien modula a quien
    if (e == 8 && std::abs (val (*a, "vcs3_env_trig") - val (*d, "vcs3_env_trig")) > 0.5f) d = a;
    const float hpA = e == 7 ? val (*a, "arp2600_filter_mode") : 0; if (e == 7 && std::abs (hpA - val (*b, "arp2600_filter_mode")) > 0.1f) b = a;
    for (auto& [id, v] : a->values)
    {
        if (! id.startsWith (pre) || id == ids::engineOn (e) || id == ids::engineLevel (e)) continue;
        const auto g = SoundGenerator::groupOf (id); const auto* from = g == "filter" ? b : (g == "env" ? d : a); out.v[id] = from == a ? v : val (*from, id);
    }
    out.v[ids::engineLevel (e)] = val (*a, ids::engineLevel (e));
    for (auto& [id, v] : out.v) if (id != ids::engineLevel (e)) if (auto* p = state.getParameter (id)) v = nudge (r, *p, id.substring (pre.length()), v, amount);
    return out;
}

//============================================================================== dar funcion a un motor
struct Shaper
{
    const AudioProcessorValueTreeState& state; Voice& x; String pre { prefixOf (x.engine) };
    void set (const char* n, float real) { const String id = pre + n; if (auto* p = state.getParameter (id)) x.v[id] = p->convertTo0to1 (real); }
    float real (const char* n) const { const String id = pre + n; auto it = x.v.find (id); auto* p = state.getParameter (id); return p != nullptr && it != x.v.end() ? p->convertFrom0to1 (it->second) : 0.0f; }
    void cap (const char* n, float hi) { set (n, jmin (hi, real (n))); }
    void atLeast (const char* n, float lo) { set (n, jmax (lo, real (n))); }
    void lowpass (float hz) { if (x.engine == 4) { cap ("l1_lpf", hz); cap ("l2_lpf", hz); } else if (x.engine != 5) cap ("cutoff", hz); }
    void highpass (float hz) { if (x.engine == 2) atLeast ("hpf", hz); if (x.engine == 3) atLeast ("hpf", hz > 400 ? 3.0f : 2.0f); if (x.engine == 4) { atLeast ("l1_hpf", hz); atLeast ("l2_hpf", hz); } }
    void octaveUp()
    {
        switch (x.engine)
        {
            case 0: for (auto* n : { "osc1_range", "osc2_range", "osc3_range" }) set (n, jmin (4.0f, real (n) + 1)); break;
            case 2: for (auto* n : { "vco1_range", "vco2_range" }) set (n, jmin (3.0f, real (n) + 1)); break;
            case 3: set ("range", 2); break;
            case 4: set ("l1_feet", 2); set ("l2_feet", 2); break;
            case 6: for (auto* n : { "s1_coarse", "s2_coarse" }) set (n, jmin (24.0f, real (n) + 12)); break;
            default: break;
        }
    }
    void amp (float a, float d, float s, float rl)
    {
        auto four = [&] (const String& p) { set ((p + "attack").toRawUTF8(), a); set ((p + "decay").toRawUTF8(), d); set ((p + "sustain").toRawUTF8(), s); set ((p + "release").toRawUTF8(), rl); };
        switch (x.engine)
        {
            case 0: case 1: case 6: four ("a_"); break;
            case 2: four ("e2_"); break;
            case 3: set ("vca_mode", 0); four ({}); break;
            case 4: four ("l1_"); four ("l2_"); break;
            case 5: for (int o = 1; o <= 6; ++o) { const String p = "op" + String (o) + "_"; set ((p + "attack").toRawUTF8(), a); set ((p + "decay").toRawUTF8(), jmin (d, jmax (0.03f, real ((p + "decay").toRawUTF8())))); set ((p + "sustain").toRawUTF8(), s); set ((p + "release").toRawUTF8(), rl); } break;
            case 7: four ({}); break;
            case 8: set ("env_attack", a); set ("env_decay", s > 0 ? rl : d); set ("env_trig", s > 0 ? 0.0f : 1.0f); if (s <= 0) { set ("env_on", 0.001f); set ("env_off", 10.0f); } set ("env_vca", 1); break;
            default: break;
        }
    }
    void moving (Random& r)
    {
        const float hz = chance (r, 0.5f) ? inRange (r, 0.2f, 1.0f) : inRange (r, 1.5f, 6.0f);
        switch (x.engine)
        {
            case 1: set ("lfo_rate", hz); set ("lfo_filter", inRange (r, 0.15f, 0.35f)); set ("lfo_pw", 0.4f); break;
            case 2: set ("lfo_rate", hz); set ("lfo_vcf", inRange (r, 0.25f, 0.5f)); set ("lfo_pwm", 0.4f); break;
            case 3: set ("lfo_rate", hz); set ("lfo_vcf", inRange (r, 0.2f, 0.45f)); set ("pulse", 1); set ("pwm_src", 1); set ("pw", 0.8f); break;
            case 4: set ("ring_depth", inRange (r, 0.3f, 0.6f)); set ("ring_speed", hz); break;
            case 6: set ("lfo_rate", hz); set ("lfo_filter", inRange (r, 0.35f, 0.6f)); cap ("cutoff", 2500); break;
            case 7: { const bool sh = chance (r, 0.4f); set ("vco3_lf", 1); set ("vco3_lfrate", hz); set ("sh_rate", hz * 2.5f); set ("vco3_level", 0); set ("c1_src", sh ? 2.0f : 3.0f); set ("c1_dst", 3); set ("c1_amt", inRange (r, 0.25f, 0.5f)); break; }
            case 8: set ("pin_25", 1); set ("osc3_lf", 1); set ("osc3_rate", hz); set ("osc3_square", 0); set ("osc3_tri", 1); set ("depth_filter", inRange (r, 0.25f, 0.45f)); break;
            default: break;
        }
    }
};

struct Plan { char family; std::vector<Role> first, extra; };     // dos funciones de base y las que se pueden sumar
const std::vector<Plan>& plans()
{
    using R = Role;
    static const std::vector<Plan> l {
        { 'B', { R::sub, R::harmonics },    { R::attack, R::movement } },   { 'B', { R::body, R::attack },     { R::sub, R::character } },
        { 'B', { R::body, R::movement },    { R::attack } },                { 'L', { R::body, R::harmonics },  { R::attack, R::air } },
        { 'L', { R::body, R::character },   { R::attack, R::harmonics } },  { 'P', { R::body, R::attack },     { R::texture, R::harmonics } },
        { 'D', { R::body, R::harmonics },   { R::air, R::movement } },      { 'D', { R::body, R::movement },   { R::air, R::texture } },
        { 'D', { R::body, R::air },         { R::attack, R::movement } },   { 'K', { R::body, R::attack },     { R::harmonics, R::air } },
        { 'K', { R::body, R::attack },      { R::movement, R::texture } },  { 'R', { R::body, R::harmonics },  { R::attack } },
        { 'S', { R::body, R::harmonics },   { R::air, R::sub } },           { 'T', { R::body, R::texture },    { R::movement, R::air } },
        { 'X', { R::body, R::character },   { R::movement, R::texture } },  { 'F', { R::body, R::texture },    { R::movement, R::character } },
    };
    return l;
}
/** Que motores hacen bien cada funcion (repetidos = mas probables). El resto igual puede salir: es una preferencia. */
const char* enginesFor (Role r)
{
    switch (r)
    {
        case Role::sub:       return "003350817";   case Role::attack:   return "556660271";   case Role::harmonics: return "244615203";
        case Role::texture:   return "887763415";   case Role::movement: return "332288714";   case Role::air:       return "446613582";
        case Role::character: return "778842150";   default:             return "012345678";
    }
}

Voice makeLayer (Random& r, const AudioProcessorValueTreeState& state, Role role, char family, int engine)
{
    const char* fam = "L"; const char sound[2] = { family, 0 }; char trait = 0;
    switch (role)
    {
        case Role::sub: fam = "B"; trait = 'g'; break;
        case Role::attack: fam = family == 'B' ? pick (r, { "K", "P", "B" }) : pick (r, { "K", "P" }); break;
        case Role::harmonics: fam = family == 'B' ? pick (r, { "L", "B", "R" }) : family == 'D' ? pick (r, { "S", "D" }) : family == 'K' ? "K" : pick (r, { "L", "S", sound }); break;
        case Role::texture: fam = "T"; break;
        case Role::movement: fam = family == 'B' ? "B" : pick (r, { "D", "S" }); break;
        case Role::air: fam = pick (r, { "T", "S", "D" }); trait = 'b'; break;
        case Role::character: fam = pick (r, { "X", "X", "R", "L" }); break;
        default: fam = sound; break;
    }
    auto v = breed (r, state, engine, fam[0], trait, 0.9f); Shaper s { state, v };
    const bool slow = family == 'D' || family == 'S' || family == 'T';
    switch (role)
    {
        case Role::sub:       s.lowpass (inRange (r, 180, 380)); s.amp (0.004f, 0.6f, 0.95f, 0.14f); break;
        case Role::attack:    s.amp (0.001f, inRange (r, 0.06f, 0.24f), 0, inRange (r, 0.05f, 0.18f)); s.highpass (250); if (chance (r, 0.45f)) s.octaveUp(); break;
        case Role::harmonics: s.highpass (inRange (r, 250, 600)); if (family != 'B' && chance (r, 0.55f)) s.octaveUp(); if (slow) s.amp (inRange (r, 0.4f, 1.0f), 1.5f, 0.9f, inRange (r, 1.0f, 2.2f)); else if (family == 'K' || family == 'P') s.amp (0.004f, inRange (r, 0.4f, 1.4f), 0.1f, 0.4f); else s.amp (inRange (r, 0.005f, 0.05f), 0.6f, 0.8f, 0.25f); break;
        case Role::movement:  s.moving (r); s.amp (slow ? inRange (r, 0.3f, 0.8f) : 0.006f, 1.0f, 0.9f, slow ? 1.6f : 0.2f); break;
        case Role::texture:   s.amp (slow ? 0.6f : 0.02f, 1.0f, slow ? 0.85f : 0.5f, slow ? 1.8f : 0.4f); break;
        case Role::air:       s.highpass (inRange (r, 700, 1400)); s.octaveUp(); s.amp (slow ? inRange (r, 0.6f, 1.3f) : 0.05f, 1.2f, 0.8f, slow ? 2.2f : 0.5f); break;
        default: break;
    }
    return v;
}
/** Nivel de la capa respecto del cuerpo, en dB. */
float targetFor (Role r) { switch (r) { case Role::sub: return 0.0f; case Role::attack: return -1.0f; case Role::harmonics: return -5.0f; case Role::movement: return -4.0f; case Role::texture: return -8.0f; case Role::air: return -9.0f; case Role::character: return -5.0f; default: return 0.0f; } }
/** Una capa se queda si cambia de verdad lo que se escucha. */
bool useful (const Layer& l) { return l.adds > 3.2f && l.bandsWon >= 3; }
constexpr float loudTarget = -4.5f;
}

Snapshot SoundGenerator::generate (uint32 seed, const Settings& set, const AudioProcessorValueTreeState& state)
{
    Random r ((int64) seed * 2654435761LL + 17); r.nextInt();
    std::array<bool, numEngines> on {}; std::array<float, numMacros> mac {}; float character = 0; Map out;
    auto current = [&state] (const String& id) { auto* p = state.getParameter (id); return p != nullptr ? p->getValue() : 0.0f; };
    auto put = [&out, &on] (const Voice& v) { for (auto& [id, x] : v.v) out[id] = x; on[(size_t) v.engine] = true; };
    std::unique_ptr<Bench> bench;
    auto listen = [&] (const Voice& v, int note)                                       // el motor solo, tal como quedaria
    {
        if (bench == nullptr) bench = std::make_unique<Bench>();
        Snapshot s; for (auto& kv : v.v) s.push_back (kv); s.push_back ({ ids::engineLevel (v.engine), 0.5f });
        for (int m = 0; m < numMacros; ++m) s.push_back ({ ids::macro (m), m == 5 ? 0.0f : mac[(size_t) m] }); return bench->solo (s, v.engine, note);
    };
    // ---- macros: cerca del centro; TEXTURA, MOVIMIENTO, ESPACIO y CHARACTER son un condimento y muchas veces quedan en cero
    auto spice = [&r] (float p, float hi) { return chance (r, p) ? r.nextFloat() * hi : 0.0f; };
    const auto& st = styles()[(size_t) jlimit (0, (int) styles().size() - 1, set.style)];
    if (set.mode == Mode::style)
    {
        for (int m = 0; m < numMacros; ++m) mac[(size_t) m] = inRange (r, st.macro[(size_t) m].first, st.macro[(size_t) m].second);
        character = inRange (r, st.character.first, st.character.second);
    }
    else
    {
        mac = { 0.5f + bell (r) * 0.18f, 0.5f + bell (r) * 0.16f, spice (0.45f, 0.6f), spice (0.3f, 0.4f), inRange (r, 0.3f, 0.9f), spice (0.4f, 0.5f), 0.5f + bell (r) * 0.08f, 0.5f + bell (r) * 0.12f };
        character = spice (0.5f, set.mode == Mode::classic ? 0.7f : 0.5f);
    }

    if (set.locks.count ("macros") > 0) for (int m = 0; m < numMacros; ++m) mac[(size_t) m] = current (ids::macro (m));

    // ---- que funciones va a tener el sonido
    char family = 'L'; std::vector<Role> want, extra; std::vector<Voice> given; float third = 0.0f; const char* allowed = nullptr; String styleEngines;
    if (set.mode == Mode::hybrid)
    {
        const auto& p = plans()[(size_t) r.nextInt ((int) plans().size())]; family = p.family; want = p.first; extra = p.extra; third = 0.45f;
        for (int e = 0; e < numEngines; ++e)                                            // un motor bloqueado y encendido ya es parte del sonido
            if (set.locks.count (engines()[(size_t) e].id) > 0 && current (ids::engineOn (e)) > 0.5f)
            { Voice v; v.engine = e; const String pre = prefixOf (e); for (auto* q : state.processor.getParameters()) if (auto* rp = dynamic_cast<RangedAudioParameter*> (q)) if (rp->getParameterID().startsWith (pre)) v.v[rp->getParameterID()] = rp->getValue(); given.push_back (v); }
    }
    else if (set.mode == Mode::style)
    {
        family = st.families[r.nextInt ((int) std::strlen (st.families))]; for (int e : st.engines) styleEngines << e; allowed = styleEngines.toRawUTF8();
        want = { Role::body }; if (chance (r, 0.5f)) for (auto& p : plans()) if (p.family == family) { want = p.first; break; }
    }
    else { static const char f[] = "BBLLPPDDKKRSTFX"; family = f[r.nextInt (15)]; want = { Role::body }; }

    const int note = family == 'B' ? 36 : 55; LayerAnalysis mix; std::vector<Voice> layers;
    auto addLayer = [&] (Voice v, Role role, bool fixed)
    {
        mix.add (v.engine, listen (v, note), Bench::rate, Bench::noteOff); auto& L = mix.layers.back(); layers.push_back (std::move (v));
        const float ref = mix.layers.size() > 1 ? mix.layers[0].loud + Decibels::gainToDecibels (mix.layers[0].gain) : L.loud; if (! fixed) L.gain = Decibels::decibelsToGain (jlimit (-30.0f, 30.0f, ref + targetFor (role) - L.loud));
    };
    auto drop = [&] { mix.removeLast(); layers.pop_back(); };
    auto freeEngine = [&] (Role role, const char* only)
    {
        for (int t = 0; t < 40; ++t)
        {
            const char* pool = only != nullptr && *only != 0 ? only : (chance (r, 0.12f) ? "012345678" : enginesFor (role)); const int e = pool[r.nextInt ((int) std::strlen (pool))] - '0'; bool used = false;
            for (auto& l : layers) used |= l.engine == e; if (used || set.locks.count (engines()[(size_t) e].id) > 0 && set.mode != Mode::classic) continue; return e;
        }
        return -1;
    };
    for (auto& g : given) { addLayer (g, Role::body, true); mix.layers.back().gain = current (ids::engineLevel (g.engine)) * 2.0f; }
    if (! given.empty())                                                                 // lo bloqueado hace de cuerpo: se buscan las funciones que faltan
    {
        mix.evaluate(); std::set<char> have; for (auto& l : mix.layers) have.insert ((char) l.role);
        want.erase (std::remove_if (want.begin(), want.end(), [&] (Role q) { return have.count ((char) q) > 0; }), want.end()); if (want.size() > 1 || given.size() > 1) want.resize (want.empty() ? 0 : 1);
    }

    for (size_t w = 0; w < want.size(); ++w)
    {
        const Role role = want[w]; bool done = false;
        for (int tryN = 0; tryN < 6 && ! done; ++tryN)
        {
            const int e = set.mode == Mode::classic ? jlimit (0, numEngines - 1, set.selectedEngine) : freeEngine (role, allowed); if (e < 0) break;
            addLayer (role == Role::body ? breed (r, state, e, family, set.mode == Mode::style ? st.trait : (char) 0, set.mode == Mode::classic ? 1.35f : 1.0f) : makeLayer (r, state, role, family, e), role, false);
            const auto& L = mix.layers.back(); bool ok = L.loud > -38.0f && L.loud < 6.0f && std::isfinite (L.loud);
            if (role == Role::body && L.noise > 0.45f && family != 'F' && family != 'T' && family != 'X') ok = false;      // el cuerpo no puede ser puro ruido
            if (family == 'B' && role == Role::body && L.low < 0.25f) ok = false;                                           // un bajo tiene que tener graves
            if (ok && layers.size() > 1)
            {
                mix.evaluate(); const size_t k = layers.size() - 1;
                if (! useful (mix.layers[k])) { mix.layers[k].gain *= 1.5f; mix.evaluate(); }
                for (size_t i = 0; i < k && ok; ++i) if (mix.lowPhase ((int) i, (int) k) < -3.0f) ok = false;               // se cancelan abajo
                bool all = ok; for (auto& l : mix.layers) all &= useful (l); if (! all && tryN < 5) ok = false;
            }
            if (! ok && (tryN < 5 || L.loud <= -38.0f)) { drop(); continue; }
            done = true;
        }
    }
    // ---- tercera y cuarta capa: se prueban, y solo quedan si aportan sin tapar a las que ya estan
    for (auto role : extra)
    {
        if (layers.size() >= 4 || layers.size() < 2 || ! chance (r, layers.size() == 2 ? third : 0.25f)) continue;
        const int e = freeEngine (role, nullptr); if (e < 0) continue;
        addLayer (makeLayer (r, state, role, family, e), role, false); mix.evaluate(); bool ok = mix.layers.back().loud > -38.0f; for (auto& l : mix.layers) ok &= useful (l);
        ok &= mix.layers.back().adds > 4.5f; for (size_t i = 0; i + 1 < layers.size(); ++i) ok &= mix.lowPhase ((int) i, (int) layers.size() - 1) > -2.0f; if (! ok) drop();
    }

    // ---- niveles: volumen parejo entre semillas y sin saturar por suma
    if (! layers.empty())
    {
        const bool fixed = ! given.empty(); float top = 0.0f; for (auto& l : mix.layers) top = jmax (top, l.gain * 0.5f);
        float g = fixed ? 1.0f : Decibels::decibelsToGain (loudTarget - mix.loudness()); if (g * mix.peak() > 1.3f && ! fixed) g = 1.3f / mix.peak(); if (g * top > 1.0f) g = 1.0f / top;
        for (size_t i = 0; i < layers.size(); ++i) { put (layers[i]); out[ids::engineLevel (layers[i].engine)] = jlimit (0.03f, 1.0f, mix.layers[i].gain * 0.5f * g); }
    }
    else { const int e = set.mode == Mode::classic ? set.selectedEngine : 0; put (breed (r, state, e, 'L', 0, 1.0f)); }

    // ---- los motores apagados tambien quedan con un sonido hecho: al prenderlos suenan, y misma semilla = mismo estado completo
    for (int e = 0; e < numEngines; ++e)
    {
        if (on[(size_t) e]) continue; Random er ((int64) seed * 7919 + 1 + e * 104729); auto v = breed (er, state, e, family, 0, 1.0f);
        for (auto& [id, x] : v.v) if (out.count (id) == 0) out[id] = x;
    }
    Snapshot s;
    for (int e = 0; e < numEngines; ++e) { s.push_back ({ ids::engineOn (e), on[(size_t) e] ? 1.0f : 0.0f }); s.push_back ({ ids::engineLevel (e), out[ids::engineLevel (e)] }); out.erase (ids::engineLevel (e)); }
    for (int m = 0; m < numMacros; ++m) s.push_back ({ ids::macro (m), jlimit (0.0f, 1.0f, mac[(size_t) m]) });
    s.push_back ({ "@v2", 1.0f }); s.push_back ({ ids::character, character }); for (auto& kv : out) s.push_back (kv);
    return onlyGroups (withoutLocked (std::move (s), set.locks), set.only);
}

/** MUTAR: el mismo sonido, corrido. No prende ni apaga motores y respeta la afinacion. */
Snapshot SoundGenerator::mutate (const AudioProcessorValueTreeState& state, uint32 seed, const Settings& set)
{
    Random r ((int64) seed * 2654435761LL + 91); r.nextInt(); const float amount = jlimit (0.0f, 1.0f, set.mutateAmount); Snapshot s;
    auto current = [&state] (const String& id) { auto* p = state.getParameter (id); return p != nullptr ? p->getValue() : 0.0f; };
    int active = 0; for (int e = 0; e < numEngines; ++e) active += current (ids::engineOn (e)) > 0.5f;
    for (int e = 0; e < numEngines; ++e)
    {
        const bool on = current (ids::engineOn (e)) > 0.5f; const float lv = current (ids::engineLevel (e));
        s.push_back ({ ids::engineOn (e), on ? 1.0f : 0.0f }); s.push_back ({ ids::engineLevel (e), on && active > 1 ? jlimit (0.03f, 1.0f, lv * Decibels::decibelsToGain (bell (r) * 7.0f * amount)) : lv });
        if (! on) continue; const String pre = prefixOf (e);
        for (auto* p : state.processor.getParameters())
            if (auto* rp = dynamic_cast<RangedAudioParameter*> (p))
            { const auto id = rp->getParameterID(); if (id.startsWith (pre) && id != ids::engineOn (e) && id != ids::engineLevel (e)) s.push_back ({ id, nudge (r, *rp, id.substring (pre.length()), rp->getValue(), 0.4f + amount * 3.0f) }); }
    }
    if (active == 0) s[0].second = 1.0f;                                                 // nunca dejar el instrumento mudo
    for (int m = 0; m < numMacros; ++m) { const float v = current (ids::macro (m)); const bool dry = v < 0.001f; s.push_back ({ ids::macro (m), dry ? v : jlimit (0.0f, 1.0f, v + bell (r) * amount * 0.6f) }); }
    const float c = current (ids::character); s.push_back ({ ids::character, c < 0.001f ? c : jlimit (0.0f, 1.0f, c + bell (r) * amount * 0.5f) });
    return onlyGroups (withoutLocked (std::move (s), set.locks), set.only);
}
}
