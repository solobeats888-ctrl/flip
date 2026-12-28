#include <juce_dsp/juce_dsp.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Core/LayerAnalysis.h"
#include "Core/Bench.h"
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
        const int N = argc > 2 ? atoi (argv[2]) : 200; int layers = 0, no1 = 0, no2 = 0, gen = 0; std::map<int, std::array<int, 3>> c; std::map<int, std::array<int, 2>> per; double nt = 0, n0 = 0; int noisyTex = 0, noisyNo = 0; int hit = 0;
        for (int i = 0; i < N; ++i) {
            Gen::Settings s; s.mode = Gen::Mode::hybrid; Gen::apply (p.state, init0); Gen::apply (p.state, Gen::generate ((juce::uint32) (1000 + i * 37), s, p.state));
            setN (p, "arp_on", 0); setN (p, "character", 0); setN (p, "macro_space", 0); std::vector<int> on; for (int e = 0; e < numEngines; ++e) if (getN (p, ids::engineOn (e)) > .5f) on.push_back (e);
            const auto full = analyse (render (p, { 48, 55, 60 })); double bmax = 0; for (double v : full.band) bmax = juce::jmax (bmax, v);
            int useless = 0, big = 0; const float tex = getN (p, "macro_texture");
            for (int e : on) { std::vector<int> rest; for (int k : on) if (k != e) rest.push_back (k); only (p, rest); const auto a = analyse (render (p, { 48, 55, 60 }));
                double d = 0; int n = 0; for (int b = 3; b < 29; ++b) if (full.band[(size_t) b] > bmax * 1e-3) { d += std::abs (dB (full.band[(size_t) b]) - dB (a.band[(size_t) b])); ++n; } d /= juce::jmax (1, n);
                ++layers; ++per[e][0]; { auto cut = [] (const juce::AudioBuffer<float>& z) { juce::AudioBuffer<float> q (2, 8192); for (int c = 0; c < 2; ++c) q.copyFrom (c, 0, z, c, 0, 8192); return q; }; only (p, on); const auto f1 = analyse (cut (render (p, { 48, 55, 60 }, .2, .0))); only (p, rest); const auto f2 = analyse (cut (render (p, { 48, 55, 60 }, .2, .0))); double d1 = 0, b1 = 0; int n1 = 0; for (double v : f1.band) b1 = juce::jmax (b1, v); for (int b = 3; b < 29; ++b) if (f1.band[(size_t) b] > b1 * 1e-3) { d1 += std::abs (dB (f1.band[(size_t) b]) - dB (f2.band[(size_t) b])); ++n1; } hit += juce::jmax (d, d1 / juce::jmax (1, n1)) < 1.0; } if (d < 1.0) { ++no1; ++useless; ++per[e][1]; } if (d < 2.0) ++no2; if (d > 4.0) ++big;
                only (p, { e }); const auto x = analyse (render (p, { 48, 55, 60 })); setN (p, "macro_texture", 0); const auto y = analyse (render (p, { 48, 55, 60 })); setN (p, "macro_texture", tex); nt += x.flat; n0 += y.flat; noisyTex += x.flat > .3; noisyNo += y.flat > .3; }
            auto& q = c[(int) on.size()]; ++q[0]; q[1] += useless > 0; q[2] += useless; gen += useless > 0; }
        printf ("CAPAS n=%d capas=%d cambio<1dB=%d cambio<2dB=%d sonidos_con_capa_inaudible=%d | ruido medio con textura %.3f sin %.3f ruidosas %d / %d\n", N, layers, no1, no2, gen, nt / layers, n0 / layers, noisyTex, noisyNo);
        printf ("  contando tambien el golpe de la nota: %d capas que no se oyen\n", hit);
        for (auto& [k, v] : c) printf ("  %d motores: %d sonidos, %d con capa inaudible\n", k, v[0], v[1]); for (auto& [k, v] : per) printf ("  %s %d/%d\n", engines()[(size_t) k].character, v[1], v[0]); }
    if (w ("presets")) {
        for (auto& pr : p.presets.all()) if (pr.factory) { Gen::apply (p.state, pr.values); const auto s = analyse (render (p, { 48, 55, 60 })); const auto lo = analyse (render (p, { 36 })); printf ("PRESET %-24s dBA=%6.1f pico=%.2f grave=%6.1f\n", pr.name.toRawUTF8(), dB (s.total) - 40, s.peak, dB (lo.total) - 40); } }
    if (what == "genv2") {
        // por modo: tiempo, volumen, pico, mudos, cantidad de motores y si cada capa aporta
        const int N = argc > 2 ? atoi (argv[2]) : 60;
        for (int mode = 0; mode < 3; ++mode) { int mute = 0, clip = 0; std::map<int, int> cnt; double t = 0, tm = 0; std::vector<double> L; int noisy = 0; std::map<char, int> roles; int weak = 0, ls = 0; std::vector<int> eng (9, 0);
            for (int i = 0; i < N; ++i) { Gen::Settings s; s.mode = (Gen::Mode) mode; s.style = i % 5; s.selectedEngine = i % 9; Gen::apply (p.state, init0); const auto t0 = std::chrono::steady_clock::now(); const auto snap = Gen::generate ((juce::uint32) (500 + i * 13), s, p.state); const double dt = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count(); t += dt; tm = juce::jmax (tm, dt);
                Gen::apply (p.state, snap); const auto a = render (p, { 48, 55, 60 }), b = render (p, { 36 }); const auto x = analyse (a), y = analyse (b); const double l = juce::jmax (dB (x.total), dB (y.total)) - 40; L.push_back (l); mute += juce::jmax (x.rms, y.rms) < 2e-3; clip += x.peak > .97; noisy += x.flat > .3; int c = 0; std::vector<int> on; for (int e = 0; e < 9; ++e) if (getN (p, ids::engineOn (e)) > .5f) { ++c; on.push_back (e); ++eng[(size_t) e]; } ++cnt[c];
                if (c > 1) { LayerAnalysis m; Bench bench; for (int e : on) m.add (e, bench.solo (snap, e, 48), Bench::rate, Bench::noteOff); m.evaluate(); for (auto& q : m.layers) { ++roles[(char) q.role]; ++ls; weak += q.adds < 1.5; } } }
            std::sort (L.begin(), L.end()); printf ("modo %d: %.0f ms promedio, %.0f peor | mudos %d saturados %d ruidosos %d | volumen p10 %.1f p50 %.1f p90 %.1f | motores", mode, t / N, tm, mute, clip, noisy, L[(size_t) N / 10], L[(size_t) N / 2], L[(size_t) (N * 9 / 10)]); for (auto& [k, v] : cnt) printf (" %d:%d", k, v); printf (" | capas flojas %d/%d funciones", weak, ls); for (auto& [k, v] : roles) printf (" %c%d", k, v); printf (" uso"); for (int v : eng) printf (" %d", v); printf ("\n"); fflush (stdout); }
        { std::vector<double> L; int i = 0; for (auto& pr : p.presets.all()) if (pr.factory && ++i % 4 == 0) { Gen::apply (p.state, pr.values); L.push_back (juce::jmax (dB (analyse (render (p, { 48, 55, 60 })).total), dB (analyse (render (p, { 36 })).total)) - 40); } std::sort (L.begin(), L.end()); printf ("presets con la misma vara: p10 %.1f p50 %.1f p90 %.1f\n", L[L.size() / 10], L[L.size() / 2], L[L.size() * 9 / 10]); }
        // misma semilla = mismo sonido, tambien en otra copia del plugin
        int bad = 0; for (int i = 0; i < 12; ++i) { Gen::Settings s; s.mode = (Gen::Mode) (i % 3); FlipperProcessor q; bad += ! Gen::equal (Gen::generate ((juce::uint32) (77 + i), s, p.state), Gen::generate ((juce::uint32) (77 + i), s, q.state)); } printf ("semillas que no se repiten: %d de 12\n", bad); }
    if (what == "estilos") for (int st = 0; st < 5; ++st) { std::array<double, 5> m {}; int n = 0; for (int i = 0; i < 40; ++i) { Gen::Settings s; s.mode = Gen::Mode::style; s.style = st; Gen::apply (p.state, init0); Gen::apply (p.state, Gen::generate ((juce::uint32) (900 + i * 7), s, p.state)); const auto d = SoundProbe::analyse (render (p, { 48 }, 1.5, 0.8), SR, 1.5); if (d.silent) continue; ++n; for (int k = 0; k < 5; ++k) m[(size_t) k] += d.v[(size_t) k]; } printf ("%-10s brillo %.2f cuerpo %.2f movimiento %.2f textura %.2f espacio %.2f (%d suenan)\n", Gen::styleNames()[st].toRawUTF8(), m[0] / n, m[1] / n, m[2] / n, m[3] / n, m[4] / n, n); }
    if (what == "character") {
        // que cambia al girar CHARACTER: volumen, color (bandas) y ruido, contra 0%
        for (int old = 0; old < 2; ++old) for (float c : { 0.2f, 0.4f, 0.6f, 0.8f, 1.0f }) { std::vector<double> v, col, noi, end; int i = 0; for (auto& pr : p.presets.all()) { if (! pr.factory || ++i % 6 || pr.family == 'F' || pr.family == 'T') continue; Gen::apply (p.state, pr.values); p.mod->legacy.store (old); const int n = pr.family == 'B' ? 36 : 60; setN (p, "character", 0); const auto A = render (p, { n }), B = (setN (p, "character", c), render (p, { n })); const auto a = analyse (A), b = analyse (B);
            v.push_back (dB (b.total) - dB (a.total)); noi.push_back (b.flat - a.flat); if (! old && c == 1.0f && b.flat - a.flat > .2) printf ("   ruidoso al 100%%: %s %.2f -> %.2f\n", pr.name.toRawUTF8(), a.flat, b.flat); double d = 0; int k = 0; for (int q = 3; q < 29; ++q) if (juce::jmax (a.band[(size_t) q], b.band[(size_t) q]) > a.total * 1e-3) { d += std::abs (dB (b.band[(size_t) q]) - dB (a.band[(size_t) q]) - (dB (b.total) - dB (a.total))); ++k; } col.push_back (d / juce::jmax (1, k)); }
            for (auto* z : { &v, &col, &noi }) std::sort (z->begin(), z->end()); const size_t m = v.size(); printf ("%s %3.0f%%: volumen %+.1f (%+.1f a %+.1f) dB | cambio de color %.1f dB | ruido agregado %.3f, p90 %.3f\n", old ? "ANTES" : "AHORA", c * 100, v[m / 2], v[m / 10], v[m * 9 / 10], col[m / 2], noi[m / 2], noi[m * 9 / 10]); } }
    if (what == "limpio") {
        // SONIDO LIMPIO contra el sonido completo, con CHARACTER en varios puntos: diferencia de volumen
        for (float c : { 0.0f, 0.3f, 0.6f, 0.8f, 1.0f }) { std::vector<double> d; int i = 0; for (auto& pr : p.presets.all()) { if (! pr.factory || ++i % 5) continue; Gen::apply (p.state, pr.values); setN (p, "character", c); setN (p, "fx_bypass", 0); const int n = pr.family == 'B' ? 36 : 60; const auto a = analyse (render (p, { n })); setN (p, "fx_bypass", 1); const auto b = analyse (render (p, { n })); d.push_back (dB (a.total) - dB (b.total)); } setN (p, "fx_bypass", 0); std::sort (d.begin(), d.end()); printf ("CHARACTER %.0f%%: completo menos limpio, p10 %+.1f  mediana %+.1f  p90 %+.1f dB\n", c * 100, d[d.size() / 10], d[d.size() / 2], d[d.size() * 9 / 10]); } }
    if (what == "fichas") {
        // mide cada preset de fabrica: nota corta, nota larga y acorde, en su registro
        auto kw = [] (juce::AudioBuffer<float> a) { for (int c = 0; c < 2; ++c) { juce::IIRFilter hs, hp; hs.setCoefficients (juce::IIRCoefficients::makeHighShelf (SR, 1500, 0.7, 1.58f)); hp.setCoefficients (juce::IIRCoefficients::makeHighPass (SR, 38, 0.5)); hs.processSamples (a.getWritePointer (c), a.getNumSamples()); hp.processSamples (a.getWritePointer (c), a.getNumSamples()); } return a; };
        auto env = [] (const juce::AudioBuffer<float>& a, double win) { std::vector<double> v; const int n = (int) (win * SR); for (int i = 0; i + n <= a.getNumSamples(); i += n / 2) { double e = 0; for (int c = 0; c < 2; ++c) for (int k = 0; k < n; ++k) e += juce::square ((double) a.getSample (c, i + k)); v.push_back (std::sqrt (e / (2 * n))); } return v; };
        for (auto& pr : p.presets.all()) { if (! pr.factory || (argc > 2 && ! pr.name.containsIgnoreCase (argv[2]))) continue; Gen::apply (p.state, pr.values);
            const bool arp = getN (p, "arp_on") > .5f, low = pr.family == 'B' || pr.use == 'w'; const int root = low ? 36 : pr.family == 'F' || pr.family == 'R' || pr.family == 'D' ? 55 : 60;
            const std::vector<int> one = arp ? std::vector<int> { 48, 51, 55 } : std::vector<int> { root }, chord = low ? one : std::vector<int> { 48, 55, 60, 63 };
            const auto A = render (p, one, 0.15, 0.6), B = render (p, one, 2.0, 1.2), C = render (p, chord, 1.2, 0.8);
            auto stat = [&] (const juce::AudioBuffer<float>& a) { auto e = env (kw (a), 0.05); std::sort (e.begin(), e.end()); return 20 * std::log10 (e[(size_t) ((double) e.size() * 0.92)] + 1e-7); };
            auto top = [&] (const juce::AudioBuffer<float>& a) { auto e = env (kw (a), 0.05); return 20 * std::log10 (*std::max_element (e.begin(), e.end()) + 1e-7); };
            if (argc > 2) { for (auto& [id, v] : pr.values) if (id.startsWith (argc > 3 ? argv[3] : "zz")) fprintf (stderr, "%s=%s(%.3f) ", id.toRawUTF8(), id[0] == '@' ? "" : p.state.getParameter (id)->getCurrentValueAsText().toRawUTF8(), v); fprintf (stderr, "\n"); }
            if (argc > 2) for (auto* z : { &A, &B, &C }) { for (auto q : env (*z, 0.1)) fprintf (stderr, "%.0f ", 20 * std::log10 (q + 1e-6)); fprintf (stderr, " mudo=%d\n", (int) ! lic->canPlay()); }
            auto mom = [&] (const juce::AudioBuffer<float>& a) { auto e = env (kw (a), 0.2); return 20 * std::log10 (*std::max_element (e.begin(), e.end()) + 1e-7); };
            printf ("{\"m1\":%.1f,\"m2\":%.1f,", mom (B), mom (C));
            const auto e = env (B, 0.02); const double mx = *std::max_element (e.begin(), e.end()) + 1e-9; size_t on = 0; while (on < e.size() && e[on] < mx * 0.6) ++on; auto lev = [&] (double t) { double q = 0; for (int k = -4; k <= 4; ++k) q = juce::jmax (q, e[(size_t) juce::jlimit (0, (int) e.size() - 1, (int) (t / 0.01) + k)]); return 20 * std::log10 (q / mx + 1e-6); };
            const auto d = SoundProbe::analyse (B, SR, 2.0);
            double dc = 0; for (int i = 0; i < B.getNumSamples(); ++i) dc += B.getSample (0, i); dc /= B.getNumSamples();
            printf ("\"n\":\"%s\",\"e\":%d,\"short\":%.1f,\"long\":%.1f,\"chord\":%.1f,\"ltop\":%.1f,\"peak\":%.3f,\"cpeak\":%.3f,\"on\":%.2f,\"half\":%.1f,\"end\":%.1f,\"tail\":%.1f,\"dc\":%.4f,\"dna\":[%.2f,%.2f,%.2f,%.2f,%.2f],\"f\":[", pr.name.toRawUTF8(), pr.category == PresetManager::categories()[4] ? 9 : (int) (std::find (pr.engineOn.begin(), pr.engineOn.end(), true) - pr.engineOn.begin()),
                top (A), stat (B), stat (C), top (B), B.getMagnitude (0, B.getNumSamples()), C.getMagnitude (0, C.getNumSamples()), (double) on * 0.01, lev (0.8), lev (1.9), lev (2.5), dc, d.v[0], d.v[1], d.v[2], d.v[3], d.v[4]);
            // huella para comparar presets: 24 bandas en 3 tramos
            static juce::dsp::FFT fft (12); const double seg[4] = { 0, 0.18, 0.75, 1.95 }; bool first = true;
            std::vector<double> F; for (int g = 0; g < 3; ++g) { std::vector<double> bd (24, 1e-9); int fr = 0; for (int st = (int) (seg[g] * SR); st + 4096 <= (int) (seg[g + 1] * SR) || fr == 0; st += 2048, ++fr) { std::vector<float> x (8192, 0.f); for (int i = 0; i < 4096; ++i) x[(size_t) i] = (B.getSample (0, st + i) + B.getSample (1, st + i)) * (0.5f - 0.5f * std::cos (6.2831853f * i / 4096.f)); fft.performFrequencyOnlyForwardTransform (x.data()); for (int k = 2; k < 2048; ++k) { const int b = (int) (2.7 * std::log2 (k * SR / 4096 / 30.0)); if (b >= 0 && b < 24) bd[(size_t) b] += (double) x[(size_t) k] * x[(size_t) k]; } } for (auto v : bd) F.push_back (10 * std::log10 (v / fr)); }
            const double fm = *std::max_element (F.begin(), F.end()); for (auto v : F) { printf ("%s%.0f", first ? "" : ",", juce::jmax (-50.0, v - fm)); first = false; }
            printf ("]}\n"); } }
    if (w ("cpu")) {
        for (int old = 0; old < 2; ++old) for (int n : { 1, 2, 4, 9 }) { p.mod->legacy.store (old); if (n == 1) printf (old ? "como antes:\n" : "ahora:\n"); Gen::apply (p.state, init0); p.mod->legacy.store (old); std::vector<int> es; for (int e = 0; e < n; ++e) es.push_back (e); only (p, es);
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
