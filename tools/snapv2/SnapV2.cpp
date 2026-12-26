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
    p.state.state.setProperty (ids::uiMode, 1, nullptr);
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
    if (st == "engine") ed.selectEngine (1);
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
        int missing = 0; for (auto* q2 : p.getParameters()) { auto id = dynamic_cast<juce::RangedAudioParameter*> (q2)->getParameterID(); if (id.startsWith ("minimoog_") && id != "minimoog_on" && find (id.toRawUTF8()) == nullptr) { std::printf ("falta %s\n", id.toRawUTF8()); ++missing; } } ok ("KROKO tiene todos sus controles", missing == 0);
        auto* k = find ("minimoog_cutoff"); ok ("Link to controller", ed.getControlParameterIndex (*k) >= 0 && ((juce::RangedAudioParameter*) p.getParameters()[ed.getControlParameterIndex (*k)])->getParameterID() == "minimoog_cutoff");
        return 0;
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
