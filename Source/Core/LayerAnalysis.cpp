#include "LayerAnalysis.h"
#include "../Help/I18n.h"
#include <juce_dsp/juce_dsp.h>

namespace flipper
{
using namespace juce;
namespace { float dB (double p) { return (float) (10.0 * std::log10 (p + 1.0e-12)); } }

void LayerAnalysis::add (int engine, AudioBuffer<float> a, double sr, double off)
{
    rate = sr; Layer L; L.engine = engine; Print pr {}; constexpr int order = 11, N = 1 << order; const int len = a.getNumSamples();
    static thread_local dsp::FFT fft (order); static thread_local dsp::WindowingFunction<float> win ((size_t) N, dsp::WindowingFunction<float>::hann);
    std::vector<float> x ((size_t) N * 2); const float hz = (float) sr / (float) N; const double cut[] = { 0.09, off };
    int frames[3] {}; double lowE = 0, all = 1.0e-12, num = 0, den = 1.0e-12, flat = 0, fw = 0; std::vector<float> cen, lev; std::vector<double> avg ((size_t) N / 2, 0.0);
    for (int p = 0; p + N <= len; p += N / 2)
    {
        const double t = p / sr; const int part = t < cut[0] ? 0 : (t < cut[1] ? 1 : 2);
        for (int i = 0; i < N; ++i) x[(size_t) i] = (a.getSample (0, p + i) + a.getSample (1, p + i)) * 0.5f;
        std::fill (x.begin() + N, x.end(), 0.0f); win.multiplyWithWindowingTable (x.data(), (size_t) N); fft.performFrequencyOnlyForwardTransform (x.data(), true);
        double e = 0, n = 0, d = 1.0e-9; ++frames[part];
        for (int k = 1; k < N / 2; ++k)
        {
            const float f = (float) k * hz; if (f > 16000) break;
            const double w = f < 60 ? 0.35 : (f < 1500 ? 1.0 : 2.0), q = (double) x[(size_t) k] * x[(size_t) k] * w;      // peso simple del oido
            const int b = jlimit (0, bands - 1, (int) (2.75f * std::log2 (f / 35.0f))); pr[(size_t) (part * bands + b)] += (float) q; e += q;
            if (part < 2) { avg[(size_t) k] += q; if (f < 160) lowE += q; all += q; const double m = std::sqrt (q); n += m * std::log2 (f); d += m; }
        }
        if (part < 2) { num += n; den += d; if (t > 0.05) { cen.push_back ((float) (n / d)); lev.push_back (dB (e)); } }
    }
    for (int p = 0; p < parts; ++p) for (int b = 0; b < bands; ++b) pr[(size_t) (p * bands + b)] /= (float) jmax (1, frames[p]);
    for (float f = 400; f < 10000; f *= 2) { double lg = 0, ar = 0; int n = 0; for (int k = (int) (f / hz); k < (int) (2 * f / hz) && k < N / 2; ++k, ++n) { const double e = avg[(size_t) k] + 1.0e-10 * all; lg += std::log (e); ar += e; } if (n > 3) { const double w = ar; flat += w * std::exp (lg / n) / (ar / n); fw += w; } }
    // envolvente: volumen maximo de 100 ms y cuanto queda al final de la nota
    const int w = (int) (sr * 0.1); float top = 0, end = 0;
    for (int p = 0; p + w <= len; p += w / 2) { const float r = std::sqrt (0.5f * (square (a.getRMSLevel (0, p, w)) + square (a.getRMSLevel (1, p, w)))); top = jmax (top, r); if (p / sr > off - 0.25 && (p + w) / sr <= off + 0.01) end = jmax (end, r); }
    double tot = 0; for (int b = 0; b < bands; ++b) tot = jmax (tot, (double) 0); double best = 0; for (int p = 0; p < 2; ++p) { double e = 0; for (int b = 0; b < bands; ++b) e += pr[(size_t) (p * bands + b)]; best = jmax (best, e); }
    auto wob = [] (const std::vector<float>& v) { if (v.size() < 5) return 0.0; double m = 0, s = 0; for (size_t i = 1; i + 1 < v.size(); ++i) { const double r = v[i] - 0.5 * (v[i - 1] + v[i + 1]); s += r * r; m += 1; } return std::sqrt (s / m); };
    L.loud = dB (best) - 52.0f; L.low = (float) (lowE / all); L.bright = (float) (num / den); L.noise = fw > 0 ? (float) (flat / fw) : 0.0f; L.sustain = top > 1.0e-6f ? end / top : 0.0f;
    // movimiento: rango lento de timbre y nivel alrededor de su propia recta
    auto range = [] (const std::vector<float>& v) { const double n = (double) v.size(); if (n < 6) return 0.0; double sx = 0, sy = 0, sxx = 0, sxy = 0; for (size_t i = 0; i < v.size(); ++i) { sx += (double) i; sy += v[i]; sxx += (double) (i * i); sxy += (double) i * v[i]; } const double b = (n * sxy - sx * sy) / (n * sxx - sx * sx), c = (sy - b * sx) / n; double e = 0; for (size_t i = 0; i < v.size(); ++i) e += square (v[i] - c - b * (double) i); return std::sqrt (e / n); };
    L.motion = L.sustain > 0.2f ? (float) jlimit (0.0, 1.0, range (cen) * 1.6 + range (lev) * 0.09 + wob (cen) * 0.5) : 0.0f;
    layers.push_back (L); prints.push_back (pr); audio.push_back (std::move (a));
}
void LayerAnalysis::removeLast() { layers.pop_back(); prints.pop_back(); audio.pop_back(); }

void LayerAnalysis::evaluate()
{
    const int n = (int) layers.size(); Print sum {}; float mx = 1.0e-12f;
    for (int i = 0; i < n; ++i) for (size_t k = 0; k < sum.size(); ++k) sum[k] += prints[(size_t) i][k] * square (layers[(size_t) i].gain);
    for (float v : sum) mx = jmax (mx, v);
    for (int i = 0; i < n; ++i)
    {
        auto& L = layers[(size_t) i]; L.bandsWon = 0; std::vector<float> d;
        for (size_t k = 0; k < sum.size(); ++k)
        {
            if (sum[k] < mx * 6.0e-4f) continue;                            // 32 dB abajo del maximo: no se oye
            const float mine = prints[(size_t) i][k] * square (L.gain), rest = jmax (sum[k] - mine, mx * 1.0e-5f);
            const float c = dB ((mine + rest) / rest); d.push_back (c); if (c > 3.0f) ++L.bandsWon;
        }
        std::sort (d.begin(), d.end(), std::greater<float>()); const size_t q = jmin ((size_t) 6, d.size()); float s = 0; for (size_t k = 0; k < q; ++k) s += jmin (24.0f, d[k]); L.adds = q > 0 ? s / (float) q : 0.0f;
    }
    // funciones: se decide mirando a cada capa contra las otras
    int body = -1; float bl = -1000;
    auto lv = [this] (int i) { return layers[(size_t) i].loud + Decibels::gainToDecibels (layers[(size_t) i].gain); };
    for (int i = 0; i < n; ++i) { const float s = lv (i) - (layers[(size_t) i].sustain < 0.12f ? 12.0f : 0.0f) - (layers[(size_t) i].noise > 0.35f ? 8.0f : 0.0f); if (s > bl) { bl = s; body = i; } }
    for (int i = 0; i < n; ++i)
    {
        auto& L = layers[(size_t) i]; if (i == body) { L.role = Role::body; continue; } const auto& B = layers[(size_t) body];
        if (L.noise > 0.3f)                                          L.role = L.sustain < 0.12f ? Role::attack : (L.bright > 10.4f ? Role::air : Role::texture);
        else if (L.sustain < 0.12f && B.sustain > 0.2f)              L.role = Role::attack;
        else if (L.low > 0.6f && L.bright < B.bright - 0.3f)         L.role = Role::sub;
        else if (L.motion > 0.45f && L.motion > B.motion)            L.role = Role::movement;
        else if (L.bright > 11.3f && L.low < 0.1f)                   L.role = Role::air;
        else if (L.bright > B.bright + 0.25f)                        L.role = L.sustain < 0.12f ? Role::attack : Role::harmonics;
        else                                                         L.role = Role::character;
    }
    if (n > 1 && layers[(size_t) body].low > 0.75f)                   // el mas fuerte es puro grave y hay otro sostenido arriba: es SUB, y el otro el CUERPO
    {
        int o = -1; for (int i = 0; i < n; ++i) if (i != body && layers[(size_t) i].sustain > 0.12f && layers[(size_t) i].noise < 0.3f && layers[(size_t) i].bright > layers[(size_t) body].bright + 0.5f && (o < 0 || lv (i) > lv (o))) o = i;
        if (o >= 0 && layers[(size_t) o].role != Role::sub) { layers[(size_t) body].role = Role::sub; layers[(size_t) o].role = Role::body; }
    }
}

float LayerAnalysis::lowPhase (int a, int b) const
{
    const auto &x = audio[(size_t) a], &y = audio[(size_t) b]; const float ga = layers[(size_t) a].gain, gb = layers[(size_t) b].gain; const int n = jmin (x.getNumSamples(), y.getNumSamples());
    const float c = 1.0f - std::exp (-2.0f * MathConstants<float>::pi * 200.0f / (float) rate); float p1 = 0, p2 = 0, q1 = 0, q2 = 0; double sep = 1.0e-9, tog = 1.0e-9, ea = 1.0e-9, eb = 1.0e-9;
    for (int i = 0; i < n; ++i) { p1 += (x.getSample (0, i) * ga - p1) * c; p2 += (p1 - p2) * c; q1 += (y.getSample (0, i) * gb - q1) * c; q2 += (q1 - q2) * c; ea += p2 * p2; eb += q2 * q2; tog += square (p2 + q2); }
    sep = ea + eb; if (ea < sep * 0.08 || eb < sep * 0.08) return 0.0f;     // solo importa si las dos tienen graves
    return jmin (0.0f, dB (tog / sep));
}
float LayerAnalysis::peak() const
{
    if (audio.empty()) return 0; float m = 0; const int n = audio[0].getNumSamples();
    for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) { float s = 0; for (size_t k = 0; k < audio.size(); ++k) s += audio[k].getSample (c, i) * layers[k].gain; m = jmax (m, std::abs (s)); } return m;
}
float LayerAnalysis::loudness() const { double e = 0; for (auto& L : layers) e += std::pow (10.0, 0.1 * (L.loud + Decibels::gainToDecibels (L.gain))); return dB (e); }

String LayerAnalysis::roleName (Role r)
{
    switch (r)
    {
        case Role::body: return i18n::pick ("CUERPO", "BODY");          case Role::sub: return "SUB";
        case Role::attack: return i18n::pick ("ATAQUE", "ATTACK");      case Role::harmonics: return i18n::pick ("ARMÓNICOS", "HARMONICS");
        case Role::texture: return i18n::pick ("TEXTURA", "TEXTURE");   case Role::movement: return i18n::pick ("MOVIMIENTO", "MOVEMENT");
        case Role::air: return i18n::pick ("AIRE", "AIR");              case Role::character: return i18n::pick ("CARÁCTER", "CHARACTER");
        default: return {};
    }
}
String LayerAnalysis::roleHelp (Role r)
{
    switch (r)
    {
        case Role::body: return i18n::pick ("sostiene el sonido", "carries the sound");                 case Role::sub: return i18n::pick ("da el peso de abajo", "gives the low weight");
        case Role::attack: return i18n::pick ("marca el golpe de cada nota", "gives each note its hit"); case Role::harmonics: return i18n::pick ("agrega brillo arriba del cuerpo", "adds brightness above the body");
        case Role::texture: return i18n::pick ("pone grano y ruido", "adds grain and noise");             case Role::movement: return i18n::pick ("hace que el sonido cambie", "keeps the sound moving");
        case Role::air: return i18n::pick ("abre bien arriba", "opens the very top");                      case Role::character: return i18n::pick ("le cambia la personalidad", "changes its personality");
        default: return {};
    }
}
}
