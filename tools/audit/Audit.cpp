#include <juce_dsp/juce_dsp.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>
#include <chrono>
using namespace flipper; using Gen = SoundGenerator;
static const double SR = 48000.0; static const int BS = 256;
static void setN (FlipperProcessor& p, const juce::String& id, float v) { if (auto* q = p.state.getParameter (id)) q->setValueNotifyingHost (v); }
static float getN (FlipperProcessor& p, const juce::String& id) { return p.state.getParameter (id)->getValue(); }
static juce::AudioBuffer<float> render (FlipperProcessor& p, std::vector<int> notes, double on = 1.2, double off = 0.8)
{
    p.prepareToPlay (SR, BS);
    const int nb = (int) ((on + off) * SR / BS), offb = (int) (on * SR / BS);
    juce::AudioBuffer<float> out (2, nb * BS); out.clear();
    for (int b = 0; b < nb; ++b)
    {
        juce::AudioBuffer<float> buf (2, BS); juce::MidiBuffer m;
        if (b == 0) for (int n : notes) m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
        if (b == offb) for (int n : notes) m.addEvent (juce::MidiMessage::noteOff (1, n), 0);
        p.processBlock (buf, m);
        for (int c = 0; c < 2; ++c) out.copyFrom (c, b * BS, buf, c, 0, BS);
    }
    return out;
}
struct Spec { std::vector<double> band; double total = 0, flat = 0, rms = 0, peak = 0; };
static Spec analyse (const juce::AudioBuffer<float>& a)
{
    static juce::dsp::FFT fft (12); const int N = 4096;
    static std::vector<float> win = [] { std::vector<float> w (4096); for (int i = 0; i < 4096; ++i) w[(size_t) i] = 0.5f - 0.5f * std::cos (6.2831853f * i / 4096.0f); return w; }();
    std::vector<double> P (N / 2, 0.0); Spec s; int fr = 0;
    for (int st = 0; st + N <= a.getNumSamples(); st += N / 2, ++fr)
        for (int c = 0; c < 2; ++c) {
            std::vector<float> d (2 * N, 0.0f); for (int i = 0; i < N; ++i) d[(size_t) i] = a.getSample (c, st + i) * win[(size_t) i];
            fft.performFrequencyOnlyForwardTransform (d.data()); for (int k = 0; k < N / 2; ++k) P[(size_t) k] += (double) d[(size_t) k] * d[(size_t) k]; }
    s.band.assign (30, 0.0);
    for (int k = 2; k < N / 2; ++k) { const double f = k * SR / N; const int b = (int) std::floor (3.0 * std::log2 (f / 22.0)); if (b >= 0 && b < 30) s.band[(size_t) b] += P[(size_t) k]; 
        const double f2 = f * f, aw = (12194.0 * 12194.0 * f2 * f2) / ((f2 + 424.36) * std::sqrt ((f2 + 11599.3) * (f2 + 544496.4)) * (f2 + 12194.0 * 12194.0)); s.total += P[(size_t) k] * aw * aw; }
    // planitud por bandas: 1 = ruido, ~0 = tonal (promedio ponderado por energia, 200 Hz - 12 kHz)
    double fs = 0, fw = 0;
    for (double lo = 200; lo < 12000; lo *= 2) { const int k0 = (int) (lo * N / SR), k1 = juce::jmin (N / 2 - 1, (int) (2 * lo * N / SR)); double lg = 0, ar = 0; int n = 0;
        for (int k = k0; k < k1; ++k, ++n) { lg += std::log (P[(size_t) k] + 1e-20); ar += P[(size_t) k]; } ar /= n; const double w = ar * n; fs += w * std::exp (lg / n) / (ar + 1e-20); fw += w; }
    s.flat = fw > 0 ? fs / fw : 0;
    double e = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < a.getNumSamples(); ++i) { const double v = a.getSample (c, i); e += v * v; s.peak = juce::jmax (s.peak, std::abs (v)); }
    s.rms = std::sqrt (e / (2.0 * a.getNumSamples())); return s;
}
static double dB (double p) { return 10.0 * std::log10 (p + 1e-20); }
static void only (FlipperProcessor& p, std::vector<int> es) { for (int e = 0; e < numEngines; ++e) setN (p, ids::engineOn (e), std::find (es.begin(), es.end(), e) != es.end() ? 1.f : 0.f); }
static void clean (FlipperProcessor& p) { setN (p, "macro_movement", 0); setN (p, "macro_texture", 0); setN (p, "macro_space", 0); setN (p, ids::character, 0); }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init; juce::SharedResourcePointer<license::State> lic;
    auto P = std::make_unique<FlipperProcessor>(); auto& p = *P; p.presets.rescan();
    const juce::String what = argc > 1 ? argv[1] : "all";
    auto w = [&] (const char* s) { return what == "all" || what == s; };
    const Snapshot init0 = Gen::capture (p.state);
    if (w ("params")) {
        std::map<juce::String, int> c; int cont = 0, tot = 0;
        for (auto* q : p.getParameters()) { auto id = dynamic_cast<juce::RangedAudioParameter*> (q)->getParameterID(); ++tot; cont += p.mod->canModulate (id); juce::String k = "otros"; for (auto& e : engines()) if (id.startsWith (juce::String (e.id) + "_")) k = e.character; ++c[k]; }
        printf ("PARAMS total=%d modulables=%d\n", tot, cont); for (auto& [k, v] : c) printf ("  %s %d\n", k.toRawUTF8(), v); }
    if (w ("macros")) {
        printf ("MACROS (diferencia media por tercio de octava y nivel dBA respecto del motor limpio)\n");
        for (int e = 0; e < numEngines; ++e) {
            Gen::apply (p.state, init0); only (p, { e }); clean (p); const auto ref = analyse (render (p, { 48, 55, 60 }));
            printf ("%-15s limpio plan=%.3f |", engines()[(size_t) e].character, ref.flat);
            const char* mm[] = { "macro_texture", "macro_movement", "macro_space", "character" };
            for (auto* id : mm) for (float v : { id[0] == 'c' ? 0.6f : 0.5f, 1.0f }) { clean (p); setN (p, id, v); const auto s = analyse (render (p, { 48, 55, 60 }));
                double d = 0; int n = 0; for (int b = 4; b < 28; ++b) { d += std::abs (dB (s.band[(size_t) b] + 1e-6 * ref.total) - dB (ref.band[(size_t) b] + 1e-6 * ref.total)); ++n; }
                printf (" %s@%.1f d=%.1f niv=%+.1f plan=%.3f |", id[0] == 'c' ? "char" : id + 6, v, d / n, dB (s.total) - dB (ref.total), s.flat); }
            printf ("\n"); fflush (stdout); } }
    if (w ("hybrid")) {
        const int N = argc > 2 ? atoi (argv[2]) : 200; int layers = 0, weak = 0, masked = 0, noisy = 0, badGen = 0, silent = 0; std::map<int, int> cnt, bad; std::map<int, std::array<int, 2>> per; double coh = 0; int loud2 = 0, n4 = 0, clipHot = 0; int extraNoise = 0;
        for (int i = 0; i < N; ++i) {
            Gen::Settings s; s.mode = Gen::Mode::hybrid; Gen::apply (p.state, init0); Gen::apply (p.state, Gen::generate ((juce::uint32) (1000 + i * 37), s, p.state));
            setN (p, "arp_on", 0); std::vector<int> on; for (int e = 0; e < numEngines; ++e) if (getN (p, ids::engineOn (e)) > .5f) on.push_back (e);
            const auto full = analyse (render (p, { 48, 55, 60 })); clipHot += full.peak > 0.98;
            setN (p, "character", 0); setN (p, "macro_space", 0); 
            std::vector<Spec> L; for (int e : on) { only (p, { e }); L.push_back (analyse (render (p, { 48, 55, 60 }))); }
            double mx = 0, sum = 0; for (auto& l : L) { mx = juce::jmax (mx, l.total); sum += l.total; }
            int useless = 0;
            for (size_t k = 0; k < L.size(); ++k) { ++layers; auto& pr = per[on[k]]; ++pr[0];
                const bool wk = dB (L[k].total) < dB (mx) - 18.0; bool lead = false; double bmax = 0; std::vector<double> mix (30, 0.0); for (auto& l : L) for (int b = 0; b < 30; ++b) mix[(size_t) b] += l.band[(size_t) b]; for (double v : mix) bmax = juce::jmax (bmax, v);
                for (int b = 0; b < 30; ++b) if (mix[(size_t) b] > bmax * 1e-4 && L[k].band[(size_t) b] > 0.4 * mix[(size_t) b]) lead = true;
                const bool nz = L[k].flat > 0.30; if (L[k].rms < 1e-4) ++silent; weak += wk; masked += ! lead; noisy += nz; if (wk || ! lead || nz) { ++useless; ++pr[1]; } }
            ++cnt[(int) on.size()]; if (useless) ++bad[(int) on.size()]; badGen += useless > 0;
        }
        printf ("HIBRIDO n=%d capas=%d debiles(<-18dB)=%d enmascaradas=%d ruidosas=%d mudas=%d gen_con_capa_inutil=%d saturan=%d\n", N, layers, weak, masked, noisy, silent, badGen, clipHot);
        for (auto& [k, v] : cnt) printf ("  %d motores: %d sonidos, %d con al menos una capa que no aporta\n", k, v, bad[k]);
        for (auto& [k, v] : per) printf ("  %s: usada %d, sin aporte %d\n", engines()[(size_t) k].character, v[0], v[1]); }
    if (w ("capas")) {
        // sacar cada capa del sonido completo: cuanto cambia lo que se escucha
        const int N = argc > 2 ? atoi (argv[2]) : 200; int layers = 0, no1 = 0, no2 = 0, gen = 0; std::map<int, std::array<int, 3>> c; std::map<int, std::array<int, 2>> per; double nt = 0, n0 = 0; int noisyTex = 0, noisyNo = 0; int zero = 0;
        for (int i = 0; i < N; ++i) {
            Gen::Settings s; s.mode = Gen::Mode::hybrid; Gen::apply (p.state, init0); Gen::apply (p.state, Gen::generate ((juce::uint32) (1000 + i * 37), s, p.state));
            setN (p, "arp_on", 0); setN (p, "character", 0); setN (p, "macro_space", 0); std::vector<int> on; for (int e = 0; e < numEngines; ++e) if (getN (p, ids::engineOn (e)) > .5f) on.push_back (e);
            const auto full = analyse (render (p, { 48, 55, 60 })); double bmax = 0; for (double v : full.band) bmax = juce::jmax (bmax, v);
            int useless = 0, big = 0; const float tex = getN (p, "macro_texture");
            for (int e : on) { std::vector<int> rest; for (int k : on) if (k != e) rest.push_back (k); only (p, rest); const auto a = analyse (render (p, { 48, 55, 60 }));
                double d = 0; int n = 0; for (int b = 3; b < 29; ++b) if (full.band[(size_t) b] > bmax * 1e-3) { d += std::abs (dB (full.band[(size_t) b]) - dB (a.band[(size_t) b])); ++n; } d /= juce::jmax (1, n);
                ++layers; ++per[e][0]; if (d < 1.0) { ++no1; ++useless; ++per[e][1]; } if (d < 2.0) ++no2; if (d > 4.0) ++big;
                only (p, { e }); const auto x = analyse (render (p, { 48, 55, 60 })); setN (p, "macro_texture", 0); const auto y = analyse (render (p, { 48, 55, 60 })); setN (p, "macro_texture", tex); nt += x.flat; n0 += y.flat; noisyTex += x.flat > .3; noisyNo += y.flat > .3; }
            auto& q = c[(int) on.size()]; ++q[0]; q[1] += useless > 0; q[2] += useless; gen += useless > 0; }
        printf ("CAPAS n=%d capas=%d cambio<1dB=%d cambio<2dB=%d sonidos_con_capa_inaudible=%d | ruido medio con textura %.3f sin %.3f ruidosas %d / %d\n", N, layers, no1, no2, gen, nt / layers, n0 / layers, noisyTex, noisyNo);
        for (auto& [k, v] : c) printf ("  %d motores: %d sonidos, %d con capa inaudible\n", k, v[0], v[1]); for (auto& [k, v] : per) printf ("  %s %d/%d\n", engines()[(size_t) k].character, v[1], v[0]); }
    if (w ("presets")) {
        for (auto& pr : p.presets.all()) if (pr.factory) { Gen::apply (p.state, pr.values); const auto s = analyse (render (p, { 48, 55, 60 })); const auto lo = analyse (render (p, { 36 })); printf ("PRESET %-24s dBA=%6.1f pico=%.2f grave=%6.1f\n", pr.name.toRawUTF8(), dB (s.total) - 40, s.peak, dB (lo.total) - 40); } }
    if (w ("cpu")) {
        for (int n : { 1, 2, 4, 9 }) { Gen::apply (p.state, init0); std::vector<int> es; for (int e = 0; e < n; ++e) es.push_back (e); only (p, es);
            const auto t0 = std::chrono::steady_clock::now(); render (p, { 48, 55, 60, 64 }, 8.0, 0.0); const double t = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count(); printf ("CPU audio %d motores, 4 notas: %.1f%% de un nucleo\n", n, t / 8.0 * 100); } }
    if (w ("ui")) {
        Gen::apply (p.state, init0); std::unique_ptr<FlipperEditor> ed (static_cast<FlipperEditor*> (p.createEditor())); ed->setSize (1024, 1536);
        juce::Image im (juce::Image::ARGB, 1024, 1536, true);
        auto t = [&] (const char* n, juce::Rectangle<int> clip, int hz) { { juce::Graphics g (im); g.reduceClipRegion (clip); ed->paintEntireComponent (g, true); } const auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < 20; ++i) { juce::Graphics g (im); g.reduceClipRegion (clip); ed->paintEntireComponent (g, true); } const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count() / 20; printf ("UI %-42s %6.2f ms/cuadro x %d fps = %.0f%% de un nucleo\n", n, ms, hz, ms * hz / 10.0); };
        const juce::Rectangle<int> all (0, 0, 1024, 1536);
        ed->setMode (UiMode::play); t ("JUGAR ventana entera", all, 60); t ("JUGAR personaje respirando", { 190, 262, 185, 210 }, 20);
        ed->setMode (UiMode::design); t ("DISENO ventana entera", all, 20); 
        p.mod->setRoute (ModMatrix::lfo1, "minimoog_cutoff", 0.3f); ed->getModOverlay().refresh(); t ("DISENO con 1 ruta (repinta TODO)", all, 20); t ("DISENO columna modulacion", { 20, 540, 160, 700 }, 30);
        t ("solo una perilla", { 400, 700, 70, 70 }, 20);
        ed->setMode (UiMode::lab); t ("LAB ventana entera", all, 0); }
    P = nullptr; return 0;
}
