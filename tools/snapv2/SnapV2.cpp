// Capturas y mediciones de la interfaz V2 sin DAW.  FlipperSnapV2 salida.png [escala%] [estado]
#include "PluginProcessor.h"
#include "UI2/Editor2.h"
#include <chrono>
using namespace flipper;
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init; i18n::setLanguage (getenv ("EN") ? i18n::Lang::en : i18n::Lang::es);
    const juce::String out = argc > 1 ? argv[1] : "v2.png", st = argc > 3 ? argv[3] : "design"; const int pc = argc > 2 ? atoi (argv[2]) : 100;
    auto pr = std::make_unique<FlipperProcessor>(); auto& p = *pr;
    auto set = [&] (const char* id, float real) { auto* q = p.state.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (real)); };
    p.state.state.setProperty (ids::uiMode, st.startsWith ("play") ? 0 : (st.startsWith ("lab") ? 2 : 1), nullptr);
    if (st != "init")
    {
        set ("prophet5_on", 1); set ("minimoog_osc2_wave", 5); set ("minimoog_level", 0.72f); set ("mod_a", 0.7f); set ("mod_b", 0.6f); set ("mod_c", 0.35f); set ("lfo2_sync", 3);
        p.mod->setRoute (ModMatrix::lfo1, "minimoog_osc2_detune", 0.12f); p.mod->setRoute (ModMatrix::modC, "minimoog_mix2", -0.18f);
        p.mod->setRoute (ModMatrix::modB, "minimoog_cutoff", 0.22f); p.mod->setRoute (ModMatrix::lfo2, "minimoog_emphasis", 0.15f);
        p.state.state.setProperty ("presetName", "Kroko y el Profeta", nullptr);
    }
    if (st.startsWith ("macro")) { p.mod->setRoute (ModMatrix::macro1 + 1, "minimoog_drive", 0.3f); p.mod->setRoute (ModMatrix::macro1 + 1, "minimoog_contour", 0.25f); }
    p.prepareToPlay (48000, 512); juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; for (int i = 0; i < 36; ++i) p.processBlock (b, m);
    FlipperEditorV2 ed (p); ed.setScalePercent (pc);
    if (st == "macros") ed.design->dock.showMacros (true);
    if (st == "learn") { ed.ctx.setLearn (1); for (auto* k : ed.ctx.knobs) if (k->canLearn() ) { k->pulse = 0.8f; } }
    if (st == "hide") ed.design->dock.setOpen (false);
    if (st.startsWith ("e:")) { const int e = st.substring (2).getIntValue(); for (int k = 0; k < numEngines; ++k) p.state.getParameter (ids::engineOn (k))->setValueNotifyingHost (k == e ? 1.0f : 0.0f); ed.selectEngine (e); if (e == 7) { auto s1 = [&] (const char* i, float v) { auto* q = p.state.getParameter (i); q->setValueNotifyingHost (q->convertTo0to1 (v)); }; s1 ("arp2600_c1_amt", 0.6f); s1 ("arp2600_c3_amt", -0.35f); } }
    if (st.startsWith ("play"))
    {
        if (st == "playsave") { for (auto& pr : p.presets.all()) if (pr.name == "Kroko y el Profeta") { SoundGenerator::apply (p.state, pr.values); p.state.state.setProperty ("presetName", pr.name, nullptr); } for (auto& pr : p.presets.all()) if (pr.name == "Pluck Caramelo") { ed.play->putSound (3, pr); break; } ed.play->askName (0); }
        if (st == "playroles") { for (auto& pr : p.presets.all()) if (pr.name == "Pad Tres Capas") { SoundGenerator::apply (p.state, pr.values); p.state.state.setProperty ("presetName", pr.name, nullptr); } ed.play->measureRoles(); ed.play->waitForTest(); p.setSolo (3, true); set ("fx_space", 0); set ("character", 0.5f); ed.play->engineStates(); }
        if (st == "play3") { set ("dx7_on", 1); ed.selectEngine (8); }
        juce::AudioBuffer<float> a (2, 512); juce::MidiBuffer on; for (int n : { 48, 55, 60 }) on.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0); p.processBlock (a, on); on.clear(); for (int i = 0; i < 20; ++i) p.processBlock (a, on); ed.play->tickForTest();
        if (st == "playanim") { auto& an = ed.play->animations(); an.useManualClock (true); double t = juce::Time::getMillisecondCounterHiRes(); an.advance (t); an.trigger (0); an.trigger (7); for (int i = 0; i < 70; ++i) an.advance (t += 16); }
    }
    if (st.startsWith ("lab"))
    {
        auto& L = *ed.lab; auto click = [&] (const char* n) { for (int i = 0; i < L.rows(); ++i) { juce::ignoreUnused (n); } }; juce::ignoreUnused (click);
        L.setSearch ("kroko y"); L.clickRow (0, 100); L.setSearch (""); L.saveSnap (0); set ("minimoog_cutoff", 2600); ed.ctx.syncTimeline(); L.refresh(); L.saveSnap (1);
        ed.ctx.act ('M', i18n::tr ("MUTAR"), [&] { p.mutateSound(); }, [] { return juce::String ("35%"); }); ed.ctx.act ('B', "B", [&] { p.switchAB (1); }, [] { return juce::String ("Comparar"); }); L.setSearch ("kroko y"); L.clickRow (0, 100); L.setSearch ("");
        ed.ctx.setLock ("minimoog", true); ed.ctx.setLock ("macros", true); ed.ctx.setLock ("g:filter", true); L.refresh();
        if (st == "labfilter") { L.setCategory (5); L.toggleFace (0); L.toggleFace (6); } if (st == "labsave") L.showSave (true);
        if (st == "lablesson") { L.teacher.setQuery ("bajo 808"); L.teacher.pick (0); ed.lesson.go (1); ed.lesson.go (1); }
        L.waitForTest();
    }
    if (st.startsWith ("tour"))
    {   // tour:<pantalla>:<paso>
        auto a = juce::StringArray::fromTokens (st, ":", ""); if (a[1].startsWith ("design")) ed.selectEngine (a[1].substring (6).getIntValue()); ed.setMode (a[1] == "play" ? UiMode::play : a[1] == "lab" ? UiMode::lab : UiMode::design); if (a[1] == "lab") ed.lab->waitForTest(); ed.startTour(); ed.tour->go (a[2].getIntValue());
    }
    if (st.startsWith ("lic")) { ed.setMode (UiMode::play); license::State::setNowForTests (juce::Time::currentTimeMillis() + (st == "licend" ? 8 : 2) * 86400000LL); p.license->refresh(); ed.refreshDemo(); if (st == "lic") ed.license->open(); if (st == "licbad") { ed.license->open(); ed.license->tryForTest ("a@b.com", "1234"); } }
    if (st.startsWith ("coach"))
    {   // coach:<receta>:<paso>
        auto a = juce::StringArray::fromTokens (st, ":", ""); ed.setMode (UiMode::lab); ed.lesson.start (*teach::find (a[1]), {}); for (int i = 0; i < a[2].getIntValue(); ++i) { ed.lesson.go (1); ed.goToStep(); }
    }
    if (st == "lock") { ed.ctx.setLock ("g:filter", true); ed.ctx.setLock ("p:minimoog_osc2_detune", true); }
    if (st == "drag") ed.design->dragTo (0, { 60, 675 }, { 313, 534 }, false);
    if (st == "test")
    {
        // MACRO LEARN de punta a punta + neutralidad al 50%
        auto find = [&] (const char* id) { for (auto* k : ed.ctx.knobs) if (k->id == id) return k; return (v2::Knob*) nullptr; };
        auto ok = [] (const char* t, bool r) { std::printf ("%s: %s\n", r ? "ok" : "FALLA", t); };
        p.mod->clearRoutes(); ed.ctx.setLearn (1); ed.ctx.knobTapped (*find ("minimoog_cutoff")); ok ("paso 2", ed.ctx.learn == 2); ed.ctx.knobTapped (*find ("macro_brightness"));
        ok ("ruta creada", p.mod->depthOf (ModMatrix::macro1 + 1, "minimoog_cutoff") > 0); ed.ctx.knobTapped (*find ("minimoog_drive")); ed.ctx.knobTapped (*find ("macro_brightness"));
        ok ("segundo destino", p.mod->routes().size() == 2); ed.ctx.setLearn (0);
        const float c0 = p.state.getParameter ("minimoog_cutoff")->getValue(); set ("macro_brightness", 0.5f); p.processBlock (b, m); ok ("al 50% no cambia", std::abs (p.mod->modulatedNormalised ("minimoog_cutoff") - c0) < 1e-3f);
        set ("macro_brightness", 1.0f); p.processBlock (b, m); ok ("al 100% sube", p.mod->modulatedNormalised ("minimoog_cutoff") > c0 + 0.2f);
        ok ("macro no mueve macro", ! p.mod->setRoute (ModMatrix::macro1, "macro_space", 0.5f));
        juce::MemoryBlock mb; p.getStateInformation (mb); FlipperProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); ok ("se guarda en la sesion", q.mod->routes().size() == 2);
        for (int e = 1; e < numEngines; ++e)
        {
            ed.selectEngine (e); int miss = 0; const auto ex = ed.design->page()->extraParams(); const juce::String pre = juce::String (engines()[(size_t) e].id) + "_";
            for (auto* q3 : p.getParameters()) { auto id = dynamic_cast<juce::RangedAudioParameter*> (q3)->getParameterID(); if (id.startsWith (pre) && ! id.endsWith ("_on") && id != ids::engineLevel (e) && ! ex.contains (id) && find (id.toRawUTF8()) == nullptr) { std::printf ("   falta %s\n", id.toRawUTF8()); ++miss; } if (id == "vcs3_env_on" && find ("vcs3_env_on") == nullptr) ++miss; }
            ok ((juce::String (engines()[(size_t) e].character) + " tiene todos sus controles").toRawUTF8(), miss == 0);
        }
        {   // vumetros: miden audio real
            for (int k = 0; k < numEngines; ++k) p.state.getParameter (ids::engineOn (k))->setValueNotifyingHost (k == 1 ? 1.0f : 0.0f);
            juce::MidiBuffer nn; nn.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0); juce::AudioBuffer<float> aa (2, 512); p.processBlock (aa, nn); nn.clear(); for (int i = 0; i < 20; ++i) p.processBlock (aa, nn);
            ok ("vumetro: suena solo PROFETA", p.engineMeter (1) > 0.01f && p.engineMeter (0) < 1e-4f && p.engineMeter (8) == 0.0f);
        }
        {   // ==== interruptores, SONIDO LIMPIO, SOLO / MUTE y funciones
            auto play = [&] (FlipperProcessor& z, int n) { z.prepareToPlay (48000, 256); juce::AudioBuffer<float> out (2, 256 * 200), bb (2, 256); juce::MidiBuffer mm; mm.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0); for (int i = 0; i < 200; ++i) { z.processBlock (bb, mm); mm.clear(); for (int c = 0; c < 2; ++c) out.copyFrom (c, i * 256, bb, c, 0, 256); } return out; };
            auto lev = [] (const juce::AudioBuffer<float>& a) { return juce::Decibels::gainToDecibels (a.getRMSLevel (0, 4800, a.getNumSamples() - 4800)); };
            FlipperProcessor z; z.presets.rescan(); auto zs = [&] (const juce::String& id, float v) { z.state.getParameter (id)->setValueNotifyingHost (v); }; auto zg = [&] (const char* id) { return z.state.getParameter (id)->getValue(); };
            zs ("character", 0.9f); zs ("macro_space", 0.8f); zs ("macro_texture", 0.7f); zs ("macro_movement", 0.7f); zs ("macro_body", 0.9f); zs ("macro_width", 1.0f);
            const auto full = play (z, 48); zs ("fx_character", 0); const auto off = play (z, 48); ok ("CHARACTER apagado cambia el sonido y guarda su valor", std::abs (zg ("character") - 0.9f) < 1e-5f && std::abs (off.getSample (0, 9000) - full.getSample (0, 9000)) > 1e-4f); std::printf ("   nivel con CHARACTER al 90%%: %.1f dB, apagado: %.1f dB\n", lev (full), lev (off)); ok ("CHARACTER apagado: volumen parecido", std::abs (lev (full) - lev (off)) < 3.0f);
            zs ("fx_character", 1); zs ("fx_bypass", 1); const auto clean = play (z, 48); float side = 0; for (int i = 4800; i < clean.getNumSamples(); ++i) side = juce::jmax (side, std::abs (clean.getSample (0, i) - clean.getSample (1, i))); ok ("SONIDO LIMPIO: sin reverb ni estereo", side < 1e-5f); ok ("SONIDO LIMPIO no toca los interruptores", zg ("fx_space") > 0.5f && zg ("macro_space") > 0.79f);
            bool saved = false; for (auto& kv : SoundGenerator::capture (z.state)) saved |= kv.first == "fx_bypass"; ok ("SONIDO LIMPIO no se guarda en presets", ! saved); zs ("fx_bypass", 0); z.setSolo (3, true); const auto s1 = play (z, 48); ok ("SOLO en un motor apagado no calla nada", lev (s1) > -50); zs ("juno_on", 1); const auto s2 = play (z, 48); ok ("SOLO deja un solo motor", z.engineMeter (0) < 1e-4f && z.engineMeter (3) > 1e-3f); z.clearSoloMute(); z.setMute (3, true); play (z, 48); ok ("MUTE calla ese motor", z.engineMeter (3) < 1e-4f && z.engineMeter (0) > 1e-3f); (void) s2;
            z.applyWithHistory (z.presets.all()[10].values); ok ("un sonido nuevo limpia SOLO y MUTE", ! z.isMute (3));
            // un proyecto viejo no trae los parametros nuevos: arrancan prendidos aunque aca estuvieran apagados
            juce::MemoryBlock blk; z.getStateInformation (blk); auto xml = juce::AudioProcessor::getXmlFromBinary (blk.getData(), (int) blk.getSize()); for (int i = xml->getNumChildElements(); --i >= 0;) { auto* c = xml->getChildElement (i); const auto id = c->getStringAttribute ("id"); if (id.startsWith ("fx_") || id.endsWith ("_extra")) xml->removeChildElement (c, true); } juce::MemoryBlock old; juce::AudioProcessor::copyXmlToBinary (*xml, old);
            zs ("fx_character", 0); zs ("m1_s1_extra", 1.0f); z.setStateInformation (old.getData(), (int) old.getSize()); ok ("proyecto viejo: abre igual que antes", zg ("fx_character") > 0.5f && zg ("m1_s1_extra") < 0.01f);
            // todos los de fabrica con ficha completa
            int bad = 0; std::set<juce::String> names; std::array<int, 9> per {}; int hyb = 0; for (auto& pr : z.presets.all()) if (pr.factory) { names.insert (pr.name); int n = 0, e1 = 0; for (int e = 0; e < numEngines; ++e) if (pr.engineOn[(size_t) e]) { ++n; e1 = e; } if (n == 1) ++per[(size_t) e1]; else { ++hyb; bad += pr.roles.length() != n; } bad += pr.family == 0 || pr.use == 0 || pr.description.length() < 10 || PresetManager::useText (pr.use).isEmpty(); }
            bool forty = true; for (int v : per) forty &= v == 40; ok ("40 presets por motor, sin nombres repetidos y con ficha", forty && bad == 0 && (int) names.size() == 360 + hyb); std::printf ("   hibridos: %d\n", hyb);
            // funciones en pantalla
            for (auto& pr : p.presets.all()) if (pr.name == "E.Piano de Lujo") { SoundGenerator::apply (p.state, pr.values); p.state.state.setProperty ("presetName", pr.name, nullptr); } ed.play->measureRoles(); ok ("hibrido de fabrica: funciones de su ficha", ed.ctx.roles[5] == Role::attack && ed.ctx.roles[3] == Role::body);
            p.state.state.setProperty ("presetName", "otro", nullptr); ed.play->measureRoles(); ed.play->waitForTest(); ok ("funciones medidas en segundo plano", ed.ctx.roles[5] != Role::none && ed.ctx.roles[3] != Role::none && ed.ctx.roles[5] != ed.ctx.roles[3]); std::printf ("   DX7 %s, JUNO %s\n", LayerAnalysis::roleName (ed.ctx.roles[5]).toRawUTF8(), LayerAnalysis::roleName (ed.ctx.roles[3]).toRawUTF8());
            // un sonido por motor: cambiar, sumar, guardar
            {
                auto by = [&] (const char* n) -> const PresetManager::Preset& { for (auto& q : p.presets.all()) if (q.name == n) return q; std::printf ("no esta %s\n", n); return p.presets.all()[0]; }; auto capp = [&] { return SoundGenerator::capture (p.state); };
                auto val = [] (const Snapshot& a) { std::map<juce::String, float> m2; for (auto& kv : a) m2[kv.first] = kv.second; return m2; };
                const auto kick = by ("Bajo Panza"); p.applyWithHistory (kick.values); p.mod->setRoute (ModMatrix::lfo1, "minimoog_cutoff", 0.2f); set ("macro_space", 0.33f); const auto before = val (capp()); const auto jun = by ("Pluck Caramelo"); ed.play->putSound (3, jun); const auto after = val (capp());
                int moved = 0; for (auto& [id, v] : before) if (! id.startsWith ("juno_") && std::abs (after.at (id) - v) > 1e-4f) { std::printf ("   se movio %s\n", id.toRawUTF8()); ++moved; } ok ("sumar un motor no toca nada mas", moved == 0 && after.at ("juno_on") > 0.5f && SoundGenerator::sameEngine (after, jun.values, 3) && p.mod->depthOf (ModMatrix::lfo1, "minimoog_cutoff") > 0.1f);
                ed.play->nameSounds(); ok ("cada motor dice que sonido tiene", ed.play->soundOf (0) == "BAJO PANZA" && ed.play->soundOf (3) == "PLUCK CARAMELO"); set ("juno_cutoff", 0.9f); ed.play->nameSounds(); ok ("si lo tocas pasa a PROPIO", ed.play->soundOf (3) == "PROPIO");
                const auto mine = capp(); ed.play->saveSound (3, "Prueba Juna"); const auto saved = by ("Prueba Juna"); ok ("guarda un solo motor", PresetManager::singleEngine (saved) == 3 && saved.category == PresetManager::categories()[0]); p.applyWithHistory (by ("E.Piano Platino").values); ed.play->putSound (3, saved); const auto mix2 = val (capp()); ok ("se suma despues a otra mezcla", mix2.at ("dx7_on") > 0.5f && mix2.at ("juno_on") > 0.5f && SoundGenerator::sameEngine (mix2, mine, 3)); ed.play->nameSounds(); ok ("y muestra su nombre", ed.play->soundOf (3) == "PRUEBA JUNA");
                ok ("la mezcla completa tambien se guarda", p.presets.save ("Prueba Mezcla", "X", "", false, capp()).existsAsFile()); p.presets.rescan(); p.applyWithHistory (kick.values); p.applyWithHistory (by ("Prueba Mezcla").values); ok ("y vuelve igual", SoundGenerator::equal (capp(), [&] { Snapshot q; for (auto& kv : mix2) q.push_back (kv); auto w2 = capp(); for (auto& kv : w2) kv.second = mix2.count (kv.first) ? mix2.at (kv.first) : -9.0f; return w2; }()));
                // proyecto de la version anterior: conserva su volumen; un sonido nuevo usa el actual
                juce::MemoryBlock b1; p.getStateInformation (b1); auto x1 = juce::AudioProcessor::getXmlFromBinary (b1.getData(), (int) b1.getSize()); x1->removeAttribute ("soundVersion"); for (int i = x1->getNumChildElements(); --i >= 0;) { auto* c = x1->getChildElement (i); if (c->getStringAttribute ("id").startsWith ("fx_")) x1->removeChildElement (c, true); } juce::MemoryBlock b2; juce::AudioProcessor::copyXmlToBinary (*x1, b2);
                FlipperProcessor o; o.setStateInformation (b2.getData(), (int) b2.getSize()); const bool leg = o.mod->legacy.load(); juce::MemoryBlock b3; o.getStateInformation (b3); FlipperProcessor o2; o2.setStateInformation (b3.getData(), (int) b3.getSize()); ok ("proyecto viejo conserva su sonido, tambien al volver a guardarlo", leg && o2.mod->legacy.load()); o.applyWithHistory (kick.values); ok ("un sonido nuevo usa el volumen nuevo, y deshacer vuelve", ! o.mod->legacy.load() && o.undo() && o.mod->legacy.load());
            }
            // bloqueos con el generador nuevo
            for (int i = 0; i < 6; ++i) { SoundGenerator::Settings gs; gs.mode = SoundGenerator::Mode::hybrid; gs.locks = { "juno", "macros", "g:env" }; const auto before = SoundGenerator::capture (z.state); const auto gen = SoundGenerator::generate ((juce::uint32) (40 + i), gs, z.state); int broken = 0; for (auto& kv : gen) broken += kv.first.startsWith ("juno_") || kv.first.startsWith ("macro_") || SoundGenerator::groupOf (kv.first) == "env"; if (i == 0 || broken) ok ("GENERAR respeta motor, macros y grupo bloqueados", broken == 0); }
        }
        {   // ==== LAB
            auto cap = [&] { return SoundGenerator::capture (p.state); }; auto same = [] (const Snapshot& a, const Snapshot& c) { return SoundGenerator::equal (a, c); }; auto& L = *ed.lab;
            auto diff = [&] (const Snapshot& a, const Snapshot& c, std::function<bool (const juce::String&)> bad) { for (size_t i = 0; i < juce::jmin (a.size(), c.size()); ++i) if (a[i].first == c[i].first && std::abs (a[i].second - c[i].second) > 1e-5f && bad (a[i].first)) { std::printf ("   cambio %s\n", a[i].first.toRawUTF8()); return false; } return true; };
            ed.setMode (UiMode::lab); int nf = 0; for (auto& x : p.presets.all()) nf += x.factory; ok ("lista completa", L.rows() == (int) p.presets.all().size() && nf == 401);
            L.setSearch ("kroko"); const int k = L.rows(); ok ("buscador", k > 0 && k < 60); L.setSearch (""); L.setCategory (2); const int fm = L.rows(); ok ("categoria FM", fm == 40); L.setCategory (0); L.toggleFace (6); ok ("filtro por personaje", L.rows() > 40 && L.rows() < 70); L.toggleFace (6);
            { juce::AudioBuffer<float> a (2, 512); juce::MidiBuffer mm; mm.addEvent (juce::MidiMessage::allNotesOff (1), 0); p.processBlock (a, mm); } auto s0 = cap(); L.clickRow (3, 10); L.waitForTest(); ok ("tocar un preset lo carga y se escucha", ! same (s0, cap()) && p.isPreviewPlaying());
            { juce::AudioBuffer<float> a (2, 512); juce::MidiBuffer mm; float pk = 0; for (int i = 0; i < 40; ++i) { p.processBlock (a, mm); pk = juce::jmax (pk, a.getMagnitude (0, 512)); } ok ("la escucha suena de verdad", pk > 0.01f); p.stopPreview(); for (int i = 0; i < 40; ++i) p.processBlock (a, mm); ok ("se puede parar", ! p.isPreviewPlaying()); }
            ok ("click carga el preset", ! same (s0, cap()) && p.state.state.getProperty ("presetName") == p.presets.all()[3].name); p.undo(); ok ("deshacer vuelve", same (s0, cap()));
            L.waitForTest(); ok ("SOUND DNA medido", L.measured());
            p.setGeneratorMode (SoundGenerator::Mode::hybrid); s0 = cap(); p.generateSound (4242); auto g1 = cap(); SoundGenerator::apply (p.state, s0); p.generateSound (4242); ok ("misma semilla = mismo sonido", same (g1, cap()));
            for (auto* g : { "osc", "filter", "env", "mod" }) { SoundGenerator::apply (p.state, s0); ed.ctx.setLock (juce::String ("g:") + g, true); p.generateSound (777); p.mutateSound(); ok ((juce::String ("bloqueo de grupo ") + g).toRawUTF8(), diff (s0, cap(), [g] (const juce::String& id) { return SoundGenerator::groupOf (id) == g; }) && ! same (s0, cap())); ed.ctx.setLock (juce::String ("g:") + g, false); }
            SoundGenerator::apply (p.state, s0); ed.ctx.setLock ("p:minimoog_cutoff", true); p.generateSound (778); ok ("bloqueo de una perilla", diff (s0, cap(), [] (const juce::String& id) { return id == "minimoog_cutoff"; }) && find ("minimoog_cutoff")->locked); ed.ctx.setLock ("p:minimoog_cutoff", false);
            SoundGenerator::apply (p.state, s0); p.state.state.setProperty (ids::genOnly, "filter", nullptr); p.generateSound (779); ok ("cambiar solo el filtro", diff (s0, cap(), [] (const juce::String& id) { return SoundGenerator::groupOf (id) != "filter"; }) && ! same (s0, cap())); p.state.state.setProperty (ids::genOnly, "", nullptr);
            L.saveSnap (0); auto s1 = cap(); p.generateSound (55); L.loadSnap (0); bool near = true; { auto c = cap(); for (size_t i = 0; i < c.size(); ++i) near &= std::abs (c[i].second - s1[i].second) < 1e-4f; } ok ("snapshot vuelve al sonido", near);
            juce::MemoryBlock mb2; p.getStateInformation (mb2); FlipperProcessor q2; q2.setStateInformation (mb2.getData(), (int) mb2.getSize()); ok ("snapshot se guarda con el proyecto", q2.state.state.getProperty ("snapshot0").toString().length() > 1000);
            { const int n0 = (int) p.timeline.all().size(); set ("minimoog_cutoff", 777); ed.ctx.syncTimeline(); const auto t1 = p.timeline.all().back(); set ("minimoog_cutoff", 888); ed.ctx.syncTimeline(); ok ("historial: ediciones seguidas = un punto", (int) p.timeline.all().size() == n0 + 1 && t1.kind == 'E' && t1.sub.isNotEmpty()); }
            int bad = 0, tot = 0; for (auto& l : teach::lessons())        // cada paso de cada receta tiene que encontrar su control en la V2
            {
                ed.setMode (UiMode::lab); ed.lesson.start (l, {}); while (ed.lesson.active() && ed.lesson.index() < ed.lesson.count() - 1)
                { ed.lesson.go (1); ed.goToStep(); ++tot; const auto h = ed.coach->hole(), c = ed.coach->cardArea(); if (ed.lesson.step().target.isNotEmpty() && (h.isEmpty() || h.expanded (4).intersects (c))) { std::printf ("   %s paso %d: %s %s\n", l.id, ed.lesson.index(), ed.lesson.step().target.toRawUTF8(), h.isEmpty() ? "sin control" : "tapado"); ++bad; } ed.lesson.showMe(); if (! ed.lesson.satisfied() && juce::String (ed.lesson.step().conds[0].param) != "@note") { std::printf ("   %s no se cumple\n", l.id); ++bad; } }
                ed.lesson.stop();
            }
            std::printf ("   %d pasos revisados\n", tot); ok ("MAESTRO: todos los pasos encuentran su control", bad == 0);
        }
        for (int i = 0; i < 6; ++i) { auto e2 = std::make_unique<FlipperEditorV2> (p); e2->setMode (UiMode::lab); e2->lab->clickRow (i, 10); juce::Thread::sleep (i * 6); } ok ("cerrar la ventana mientras mide o escucha", true);
        {   // recorrido: cada paso ilumina algo y el cartel no lo tapa
            int bad = 0, tot = 0; for (int sc = 0; sc < 11; ++sc)
            {
                if (sc > 1) ed.selectEngine (sc - 2); ed.setMode (sc == 0 ? UiMode::play : sc == 1 ? UiMode::lab : UiMode::design); ed.startTour();
                for (int i = 0; ed.tour->isVisible(); ed.tour->go (1), ++i, ++tot) { const auto h = ed.tour->hole(), c = ed.tour->cardArea(); const auto o = h.getIntersection (c); if ((h.isEmpty() && ed.tour->step().target.isNotEmpty()) || o.getWidth() * o.getHeight() > 1 || i > 20) { std::printf ("   pantalla %d paso %d %s\n", sc, i, ed.tour->step().target.toRawUTF8()); ++bad; } }
            }
            std::printf ("   %d pasos de recorrido\n", tot); ok ("recorrido completo", bad == 0);
        }
        {   // prueba y licencia
            const auto now = juce::Time::currentTimeMillis(); auto at = [&] (double d) { license::State::setNowForTests (now + (juce::int64) (d * 86400000.0)); p.license->refresh(); ed.refreshDemo(); };
            at (0); ok ("en prueba: cartelito y se puede cerrar", ed.demo.isVisible() && ! ed.license->isVisible()); ed.license->open(); ok ("SEGUIR PROBANDO esta", ed.license->canKeepTrying()); ed.license->tryForTest ("a@b.com", "1234"); ok ("serial falso no activa", ! p.license->isActive() && ed.license->text().isNotEmpty()); ed.license->close(); ok ("se cierra durante la prueba", ! ed.license->isVisible());
            at (8); ok ("prueba terminada: se abre sola", ed.license->isVisible() && ! ed.license->canKeepTrying()); ed.license->close(); ok ("terminada no se puede cerrar", ed.license->isVisible()); at (0);
        }
        ed.selectEngine (0);
        int missing = 0; for (auto* q2 : p.getParameters()) { auto id = dynamic_cast<juce::RangedAudioParameter*> (q2)->getParameterID(); if (id.startsWith ("minimoog_") && id != "minimoog_on" && find (id.toRawUTF8()) == nullptr) { std::printf ("falta %s\n", id.toRawUTF8()); ++missing; } } ok ("KROKO tiene todos sus controles", missing == 0);
        auto* k = find ("minimoog_cutoff"); ok ("Link to controller", ed.getControlParameterIndex (*k) >= 0 && ((juce::RangedAudioParameter*) p.getParameters()[ed.getControlParameterIndex (*k)])->getParameterID() == "minimoog_cutoff");
        return 0;
    }
    if (st == "dna")
    {   // medidas de los presets de fabrica y prueba de la sonda
        p.presets.rescan(); SoundProbe pr2; const auto base = SoundGenerator::capture (p.state); juce::MidiMessageSequence q; q.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100), 0.0); q.addEvent (juce::MidiMessage::noteOff (1, 48), 1.5);
        auto t0 = std::chrono::steady_clock::now(); juce::AudioBuffer<float> a1 (2, 101430), a2 (2, 101430); pr2.renderNow (base, a1, 44100, q); std::printf ("primera vez %.0f ms\n", std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count());
        for (auto& x : p.presets.all()) { t0 = std::chrono::steady_clock::now(); pr2.renderNow (SoundProbe::merge (base, x.values), a1, 44100, q); auto d = SoundProbe::analyse (a1, 44100, 1.5); const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count(); std::printf ("%-28s bri %3.0f cue %3.0f mov %3.0f tex %3.0f esp %3.0f %s %4.0f ms\n", x.name.toRawUTF8(), d.v[0] * 100, d.v[1] * 100, d.v[2] * 100, d.v[3] * 100, d.v[4] * 100, d.silent ? "MUDO" : "", ms); }
        // la sonda suena igual que cargar el preset de verdad
        const auto& pv = p.presets.all()[3].values; SoundProbe pr3; pr3.renderNow (SoundProbe::merge (base, pv), a1, 48000, q); FlipperProcessor real; SoundGenerator::apply (real.state, base); SoundGenerator::apply (real.state, pv); real.prepareToPlay (48000, 256); float df = 0; juce::AudioBuffer<float> b2 (2, 256); for (int i = 0; i + 256 <= 101430; i += 256) { juce::MidiBuffer mm; for (auto* e : q) { int t = juce::roundToInt (e->message.getTimeStamp() * 48000); if (t >= i && t < i + 256) mm.addEvent (e->message, t - i); } real.processBlock (b2, mm); for (int c = 0; c < 2; ++c) for (int k = 0; k < 256; ++k) df = juce::jmax (df, std::abs (b2.getSample (c, k) - a1.getSample (c, i + k))); } std::printf ("diferencia sonda / real: %g\n", df); return 0;
    }
    if (st == "hash")
    {   // huella del audio de los 9 motores, para comparar versiones
        FlipperProcessor q; q.mod->legacy.store (true); q.prepareToPlay (48000, 512); for (int e = 0; e < numEngines; ++e) q.state.getParameter (ids::engineOn (e))->setValueNotifyingHost (1.0f);
        juce::uint64 h = 1469598103934665603ull; juce::AudioBuffer<float> a (2, 512); juce::MidiBuffer on; for (int i = 0; i < 300; ++i) { on.clear(); if (i % 60 == 0) on.addEvent (juce::MidiMessage::noteOn (1, 40 + i / 10, (juce::uint8) 100), 0); q.processBlock (a, on); for (int c = 0; c < 2; ++c) for (int k = 0; k < 512; ++k) { juce::uint32 v; std::memcpy (&v, a.getReadPointer (c) + k, 4); h = (h ^ v) * 1099511628211ull; } }
        std::printf ("%llx\n", (unsigned long long) h); return 0;
    }
    if (st == "cpulab")
    {
        juce::Image im (juce::Image::ARGB, ed.getWidth(), ed.getHeight(), true); ed.setMode (UiMode::lab); ed.lab->waitForTest();
        auto t = [&] (const char* n, juce::Rectangle<int> c) { auto one = [&] { juce::Graphics g (im); g.reduceClipRegion (c); ed.paintEntireComponent (g, true); }; one(); auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < 30; ++i) one(); std::printf ("%-24s %6.2f ms\n", n, std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count() / 30); };
        t ("LAB entera", { 0, 0, 1280, 800 }); t ("lista", { 32, 251, 450, 390 }); t ("SOUND DNA", { 921, 253, 342, 194 }); auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < 1000; ++i) ed.lab->tickForTest(); std::printf ("reloj en reposo          %6.4f ms\n", std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count() / 1000); t0 = std::chrono::steady_clock::now(); for (int i = 0; i < 20; ++i) ed.lab->refresh(); std::printf ("refrescar todo           %6.2f ms\n", std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count() / 20); return 0;
    }
    if (st == "cpuplay")
    {
        juce::Image im (juce::Image::ARGB, ed.getWidth(), ed.getHeight(), true); ed.setMode (UiMode::play);
        auto t = [&] (const char* n, juce::Rectangle<int> c, int hz) { auto one = [&] { juce::Graphics g (im); g.reduceClipRegion (c); ed.paintEntireComponent (g, true); }; one(); auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < 40; ++i) one(); const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count() / 40; std::printf ("%-34s %6.2f ms  x %2d fps = %5.1f%%\n", n, ms, hz, ms * hz / 10); };
        t ("JUGAR ventana entera", { 0, 0, 1280, 800 }, 1); t ("personaje respirando", { 40, 95, 130, 145 }, 10); t ("vumetro", { 566, 464, 10, 92 }, 12); { auto& an = ed.play->animations(); an.useManualClock (true); double tt = juce::Time::getMillisecondCounterHiRes(); an.advance (tt); an.trigger (0); an.trigger (4); for (int i = 0; i < 40; ++i) an.advance (tt += 16); }
        t ("animacion de click (2 personajes)", { 16, 68, 466, 716 }, 30); return 0;
    }
    if (st == "cpu")
    {
        juce::Image im (juce::Image::ARGB, ed.getWidth(), ed.getHeight(), true);
        auto t = [&] (const char* n, juce::Rectangle<int> c, int hz) { c = (c.toFloat() * (pc / 100.0f)).getSmallestIntegerContainer(); auto one = [&] { juce::Graphics g (im); g.reduceClipRegion (c); ed.paintEntireComponent (g, true); }; one(); auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < 40; ++i) one(); const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count() / 40; std::printf ("%-34s %6.2f ms  x %2d fps = %5.1f%%\n", n, ms, hz, ms * hz / 10); return ms * hz / 10; };
        double tot = 0; t ("ventana entera", { 0, 0, 1280, 800 }, 1);
        for (auto* k : ed.ctx.knobs) if (k->isModulated()) { auto r = k->face().expanded (13).getSmallestIntegerContainer(); tot += t (k->id.toRawUTF8(), r, 10); }
        tot += t ("onda LFO 1", { 605, 713, 130, 56 }, 10); tot += t ("onda LFO 2", { 839, 713, 130, 56 }, 10); std::printf ("TOTAL en movimiento con 4 rutas: %.1f%% de un nucleo\n", tot); return 0;
    }
    auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
    juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile (out); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
    std::printf ("OK %s %dx%d\n", out.toRawUTF8(), img.getWidth(), img.getHeight()); return 0;
}
