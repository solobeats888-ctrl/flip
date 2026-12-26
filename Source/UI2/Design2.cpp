#include "Design2.h"
#include <complex>
#include "../UI/Theme.h"
#include "../UI/DesignWidgets.h"
#include "../Help/I18n.h"

namespace flipper::v2
{
using namespace juce;
static String u8 (const char* s) { return String::fromUTF8 (s); }
static String pk (const char* a, const char* b) { return i18n::pick (a, b); }

Knob& EnginePage2::knob (const char* id, float x, float y, KnobStyle s)
{
    auto k = std::make_unique<Knob> (ctx, id, std::move (s));
    k->place (x, y); addAndMakeVisible (*k);
    knobs.push_back (std::move (k)); return *knobs.back();
}
Scope& EnginePage2::scope (Rectangle<float> r)
{
    scopes.push_back (std::make_unique<Scope>()); scopes.back()->setBounds (r.toNearestInt());
    addAndMakeVisible (*scopes.back()); return *scopes.back();
}

//============================================================================== curvas (se calculan de los valores reales)
void drawWave (Graphics& g, Rectangle<float> b, Colour c, const std::function<float (float)>& fn, float cycles)
{
    g.setColour (Colour (0xff1d2614)); g.drawHorizontalLine ((int) b.getCentreY(), b.getX() + 1, b.getRight() - 1);
    Path p; const int n = (int) b.getWidth() * 3;
    for (int i = 0; i <= n; ++i)
    {
        const float t = (float) i / (float) n, y = b.getCentreY() - fn (t * cycles) * b.getHeight() * 0.36f, x = b.getX() + 2 + t * (b.getWidth() - 4);
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    glowPath (g, p, c, 1.8f);
}

/** Respuesta del filtro con la misma realimentacion que usa cada motor. */
void drawFilter (Graphics& g, Rectangle<float> b, Colour c, FilterType type, float hz, float res, const Bands& bands)
{
    const float lo = 20, hi = 20000, mid = b.getY() + b.getHeight() * 0.42f;
    auto xOf = [&] (float f) { return b.getX() + b.getWidth() * std::log (jlimit (lo, hi, f) / lo) / std::log (hi / lo); };
    g.setColour (Colour (0xff1d2614));
    for (float dec : { 10.0f, 100.0f, 1000.0f, 10000.0f })
        for (int m = 1; m < 10; ++m) if (dec * (float) m > lo && dec * (float) m < hi && (m == 1 || m == 2 || m == 5)) g.drawVerticalLine ((int) xOf (dec * (float) m), b.getY() + 1, b.getBottom() - 1);
    g.setColour (Colour (0xff2c3a1c)); g.drawHorizontalLine ((int) mid, b.getX() + 1, b.getRight() - 1);
    for (auto& [a, z, bc] : bands) { g.setColour (bc.withAlpha (0.15f)); g.fillRect (Rectangle<float>::leftTopRightBottom (xOf (jmin (a, z)), b.getY() + 1, xOf (jmax (a, z)), b.getBottom() - 1)); }

    const float k = res * 3.95f; Path p;
    for (int i = 0; i <= 260; ++i)
    {
        const float t = (float) i / 260.0f, f = lo * std::pow (hi / lo, t);
        float mag;
        if (type == FilterType::ladder) { std::complex<float> s (1.0f, f / hz); s = s * s; s = s * s; mag = std::abs ((1.0f + 0.45f * k) / (s + k)); }
        else
        {
            const std::complex<float> s (0.0f, f / hz), den = s * s + (2.0f - 1.96f * jlimit (0.0f, 1.0f, res)) * s + 1.0f;
            mag = std::abs ((type == FilterType::lp2 ? std::complex<float> (1.0f) : (type == FilterType::bp2 ? s * 1.6f : s * s)) / den);
        }
        const float db = 20.0f * std::log10 (jmax (1.0e-5f, mag));
        const float y = jlimit (b.getY() + 4, b.getBottom() - 2, mid - db * b.getHeight() / 62.0f), x = b.getX() + 1 + t * (b.getWidth() - 2);
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    Path fill (p); fill.lineTo (b.getRight() - 1, b.getBottom() - 1); fill.lineTo (b.getX() + 1, b.getBottom() - 1); fill.closeSubPath();
    g.setColour (c.withAlpha (0.12f)); g.fillPath (fill);
    glowPath (g, p, c, 1.8f);
    g.setColour (col::mustardHi.withAlpha (0.6f)); g.drawVerticalLine ((int) xOf (hz), b.getY() + 1, b.getBottom() - 1);
}

void drawAdsr (Graphics& g, Rectangle<float> b, Colour c, float a, float d, float s, float r)
{
    auto seg = [] (float v) { return 0.08f + v * 0.9f; };
    const float k = (b.getWidth() - 16) / (seg (a) + seg (d) + 0.55f + seg (r));
    const float x0 = b.getX() + 8, top = b.getY() + 10, bot = b.getBottom() - 12, sy = bot - (bot - top) * s;
    const float xa = x0 + seg (a) * k, xd = xa + seg (d) * k, xs = xd + 0.55f * k, xr = xs + seg (r) * k;
    const char* n[] = { "A", "D", "S", "R" }; const float xx[] = { xa, xd, xs, xr };
    for (int i = 0; i < 4; ++i)
    {
        g.setColour (Colour (0xff1d2614)); g.drawVerticalLine ((int) xx[i], top, bot);
        v2::text (g, n[i], Rectangle<float> (12, 11).withCentre ({ jmin (xx[i], b.getRight() - 8), b.getBottom() - 6 }), Face::c700, 10, Colour (0xff5f7a3a), Justification::centred, 0);
    }
    Path p; p.startNewSubPath (x0, bot);
    auto curve = [&] (float xA, float yA, float xB, float yB) { for (int i = 1; i <= 24; ++i) { const float t = (float) i / 24.0f, e = (1 - std::exp (-4.0f * t)) / (1 - std::exp (-4.0f)); p.lineTo (xA + (xB - xA) * t, yA + (yB - yA) * e); } };
    curve (x0, bot, xa, top); curve (xa, top, xd, sy); p.lineTo (xs, sy); curve (xs, sy, xr, bot);
    Path f (p); f.closeSubPath(); g.setColour (c.withAlpha (0.12f)); g.fillPath (f);
    glowPath (g, p, c, 1.8f);
    g.setColour (c); for (auto q : { Point<float> (xa, top), Point<float> (xd, sy), Point<float> (xr, bot) }) g.fillEllipse (Rectangle<float> (6, 6).withCentre (q));
}

void scopeCap (Graphics& g, const String& t) { v2::text (g, t, { 8, 4, 400, 14 }, Face::c700, 11, col::scopeText, Justification::centredLeft, 0.08f); }

Rectangle<int> EnginePage2::controlRect (const String& id)
{
    for (auto* c : getChildren()) if (c->isVisible() && c->getProperties()["help"].toString() == id)
    { if (auto* k = dynamic_cast<Knob*> (c)) return (k->style.waveRing || ! k->style.ring.isEmpty()) ? k->face().expanded (20, 17).getSmallestIntegerContainer() : k->face().expanded (10).withTrimmedBottom (-28).getSmallestIntegerContainer(); return c->getBounds(); }
    return {};
}

Bands filterBands (Context& ctx, const String& id, String& cap)
{
    auto* p = ctx.proc.state.getParameter (id); const float v = p->getValue();
    auto hz = [p] (float n) { return p->convertFrom0to1 (jlimit (0.0f, 1.0f, n)); };
    Bands bands; StringArray who;
    for (auto& r : ctx.proc.mod->routesFor (id))
    {
        bands.push_back ({ hz (r.source >= ModMatrix::lfo1 ? v - r.depth : v), hz (v + r.depth), ModMatrix::sourceColour (r.source) });
        who.add (ModMatrix::sourceName (r.source));
    }
    cap = pk ("RESPUESTA", "RESPONSE") + (who.isEmpty() ? String() : u8 (" · ") + who.joinIntoString (", ") + (who.size() == 1 ? pk (" MUEVE EL CORTE", " MOVES THE CUTOFF") : pk (" MUEVEN EL CORTE", " MOVE THE CUTOFF")));
    return bands;
}

//============================================================================== KROKO (Minimoog)
class KrokoPage : public EnginePage2
{
public:
    explicit KrokoPage (Context& c) : EnginePage2 (c)
    {
        const Colour acc = accentOf (0);
        auto st = [acc] (float size, String label, String shortName = {}) { KnobStyle s; s.size = size; s.label = label; s.shortName = shortName; s.accent = acc; return s; };

        // CONTROL
        knob ("minimoog_glide", 79, 167, st (58, "GLIDE"));
        knob ("minimoog_level", 79, 277, st (58, pk ("NIVEL", "LEVEL")));

        // BANCO DE OSCILADORES
        for (int r = 0; r < 3; ++r)
        {
            const String n (r + 1), p = "minimoog_osc" + n;
            const float y = 177.0f + (float) r * 68.0f;
            auto rs = st (44, "OSC " + n + pk (" RANGO", " RANGE")); rs.showLabel = false; rs.ring = { "32'", "16'", "8'", "4'", "2'" };
            knob ((p + "_range").toRawUTF8(), 267, y + 14, rs).onChange = [this] { sum->repaint(); };
            if (r > 0)
            {
                auto ds = st (44, "OSC " + n + pk (" FRECUENCIA", " FREQUENCY"), "OSC " + n + pk (" FREC.", " FREQ.")); ds.showLabel = false; ds.bipolar = true;
                knob ((p + "_detune").toRawUTF8(), 375, y + 6, ds).onChange = [this] { sum->repaint(); };
            }
            auto ws = st (44, "OSC " + n + pk (" FORMA", " WAVE")); ws.showLabel = false; ws.waveRing = true;
            auto& w = knob ((p + "_wave").toRawUTF8(), 493, y + 14, ws);
            auto& sc = scope ({ 573, y + 7, 124, 54 });
            sc.draw = [&w, acc] (Graphics& g, Rectangle<float> b)
            { const int t = roundToInt (w.value() * 5.0f); drawWave (g, b, acc, [t] (float ph) { return waveAt (t, ph); }); scopeCap (g, w.valueText()); };
            w.onChange = [this, &sc] { sc.repaint(); sum->repaint(); };
        }

        // MEZCLADOR
        const char* mix[] = { "minimoog_mix1", "minimoog_mix2", "minimoog_mix3", "minimoog_noise" };
        for (int j = 0; j < 4; ++j)
        {
            const float x = 766.0f + (float) j * 70.0f;
            const String l = j < 3 ? "OSC " + String (j + 1) : pk ("RUIDO", "NOISE");
            auto& k = knob (mix[j], x, 165, st (52, l, j < 3 ? pk ("MEZCLA ", "MIX ") + l : l));
            bars[j].c = acc; bars[j].v = k.value(); bars[j].setBounds ((int) x - 9, 271, 18, 100); addAndMakeVisible (bars[j]);
            k.onChange = [this, j, &k] { bars[j].v = k.value(); bars[j].repaint(); if (sum) sum->repaint(); };
        }

        // SALIDA DE OSCILADORES: la suma real que entra al filtro
        sum = &scope ({ 1045, 161, 208, 140 });
        sum->draw = [this, acc] (Graphics& g, Rectangle<float> b)
        {
            auto real = [this] (const String& id) { return ctx.proc.state.getRawParameterValue (id)->load(); };
            struct O { int w; float f, lv; } o[3]; float tot = 0;
            for (int i = 0; i < 3; ++i)
            {
                const String n (i + 1);
                o[i] = { (int) real ("minimoog_osc" + n + "_wave"), std::exp2 (real ("minimoog_osc" + n + "_range") - 2.0f + (i > 0 ? real ("minimoog_osc" + n + "_detune") / 12.0f : 0.0f)), real ("minimoog_mix" + n) };
                tot += o[i].lv;
            }
            const float nz = real ("minimoog_noise"); auto rnd = std::make_shared<Random> (3);
            drawWave (g, b, acc, [=] (float ph) { float y = 0; for (auto& q : o) y += waveAt (q.w, ph * q.f) * q.lv; y += (rnd->nextFloat() * 2 - 1) * nz; return y / jmax (1.0f, tot * 0.85f + nz); });
            scopeCap (g, "OSC 1 + 2 + 3" + (nz > 0.01f ? pk (" + RUIDO", " + NOISE") : String()));
        };

        // FILTRO
        filt = &scope ({ 31, 423, 532, 64 });
        auto& cut = knob ("minimoog_cutoff", 89, 497, st (80, pk ("CORTE", "CUTOFF")));
        auto& emp = knob ("minimoog_emphasis", 213, 505, st (58, pk ("ÉNFASIS", "EMPHASIS")));
        knob ("minimoog_contour", 313, 505, st (58, pk ("CONTORNO", "CONTOUR")));
        knob ("minimoog_kbd", 413, 505, st (58, pk ("TECLADO", "KEYBOARD")));
        knob ("minimoog_drive", 513, 505, st (58, pk ("SATURACIÓN", "DRIVE")));
        cut.onChange = emp.onChange = [this] { filt->repaint(); };
        filt->draw = [this, acc, &cut, &emp] (Graphics& g, Rectangle<float> b)
        {
            String cap; const auto bands = filterBands (ctx, "minimoog_cutoff", cap);
            drawFilter (g, b, acc, FilterType::ladder, ctx.proc.state.getParameter ("minimoog_cutoff")->convertFrom0to1 (cut.value()), emp.value(), bands);
            scopeCap (g, cap);
        };

        env (588, "minimoog_f_", pk ("FILTRO ", "FILTER "), acc);
        env (932, "minimoog_a_", pk ("VOLUMEN ", "AMP "), acc);
    }

    void env (float x, const String& pre, const String& who, Colour acc)
    {
        auto& sc = scope ({ x + 13, 423, 308, 64 });
        const char* ids[] = { "attack", "decay", "sustain", "release" };
        const String lab[] = { pk ("ATAQUE", "ATTACK"), pk ("CAÍDA", "DECAY"), pk ("SOSTÉN", "SUSTAIN"), pk ("LIBERACIÓN", "RELEASE") };
        std::array<Knob*, 4> k {};
        for (int i = 0; i < 4; ++i)
        {
            KnobStyle s; s.size = 54; s.label = lab[i]; s.shortName = who + lab[i]; s.accent = acc;
            k[(size_t) i] = &knob ((pre + ids[i]).toRawUTF8(), x + 13 + 77.0f * ((float) i + 0.5f), 501, s);
            k[(size_t) i]->onChange = [&sc] { sc.repaint(); };
        }
        sc.draw = [k, acc] (Graphics& g, Rectangle<float> b) { drawAdsr (g, b, acc, k[0]->value(), k[1]->value(), k[2]->value(), k[3]->value()); };
    }

    void routesChanged() override { filt->repaint(); }

    Rectangle<float> moduleAt (Point<float> p) const override { for (auto r : { Rectangle<float> (16, 136, 124, 250), { 152, 136, 556, 250 }, { 720, 136, 300, 250 }, { 1032, 136, 232, 250 }, { 16, 400, 560, 216 }, { 588, 400, 332, 216 }, { 932, 400, 332, 216 } }) if (r.contains (p)) return r; return {}; }
    void drawStatic (Graphics& g) override
    {
        module (g, { 16, 136, 124, 250 }, "CONTROL");
        module (g, { 152, 136, 556, 250 }, pk ("BANCO DE OSCILADORES", "OSCILLATOR BANK"));
        module (g, { 720, 136, 300, 250 }, pk ("MEZCLADOR", "MIXER"));
        module (g, { 1032, 136, 232, 250 }, pk ("SALIDA DE OSCILADORES", "OSCILLATOR OUTPUT"));
        module (g, { 16, 400, 560, 216 }, pk ("FILTRO · ESCALERA 24 DB", "FILTER · 24 DB LADDER"));
        module (g, { 588, 400, 332, 216 }, pk ("CONTORNO DEL FILTRO", "FILTER CONTOUR"));
        module (g, { 932, 400, 332, 216 }, pk ("CONTORNO DE VOLUMEN", "LOUDNESS CONTOUR"));
        const String h[] = { pk ("RANGO", "RANGE"), pk ("FRECUENCIA", "FREQUENCY"), pk ("FORMA DE ONDA", "WAVEFORM"), pk ("SALIDA", "OUTPUT") };
        const float hx[] = { 255, 375, 493, 629 };
        for (int i = 0; i < 4; ++i) v2::text (g, h[i], Rectangle<float> (140, 16).withCentre ({ hx[i], 165 }), Face::c700, 11.5f, col::dim, Justification::centred, 0.06f);
        for (int r = 0; r < 3; ++r)
        {
            const float y = 177.0f + (float) r * 68.0f;
            g.setColour (Colour (0x21c89a4c)); g.drawHorizontalLine ((int) y, 165, 695);
            v2::text (g, "OSC " + String (r + 1), { 167, y + 22, 60, 24 }, Face::bebas, 19, col::mustard, Justification::centredLeft, 0.05f);
        }
        v2::text (g, pk ("REFERENCIA", "REFERENCE"), Rectangle<float> (100, 16).withCentre ({ 375, 215 }), Face::c600, 12, col::faint, Justification::centred, 0.04f);
        g.setColour (col::soft); g.setFont (font (Face::c600, 12, 0.04f));
        g.drawMultiLineText (pk ("Lo que entra al filtro, antes de las envolventes. Se actualiza al mover rango, forma o mezcla.",
                                 "What goes into the filter, before the envelopes. Updates as you move range, wave or mix."), 1047, 325, 206, Justification::left, 1.0f);
    }

private:
    Bar bars[4]; Scope* sum = nullptr; Scope* filt = nullptr;
};
std::unique_ptr<EnginePage2> createKrokoPage (Context& c) { return std::make_unique<KrokoPage> (c); }

//============================================================================== dock
void SourceChip::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat().withTrimmedBottom (1);
    g.setColour (Colours::black); g.fillRoundedRectangle (b.translated (0, 1), 10);
    g.setColour (ModMatrix::sourceColour (source)); g.fillRoundedRectangle (b, 10);
    Rectangle<float> h (4, b.getCentreY() - 7.5f, 15, 15);
    g.setColour (Colours::black.withAlpha (0.35f)); g.fillEllipse (h);
    g.setColour (Colours::white); g.fillRect (h.getCentreX() - 3.5f, h.getCentreY() - 0.75f, 7.0f, 1.5f); g.fillRect (h.getCentreX() - 0.75f, h.getCentreY() - 3.5f, 1.5f, 7.0f);
    v2::text (g, ModMatrix::sourceName (source), b.withTrimmedLeft (22), Face::c700, 12.5f, Colour (0xff0b0805), Justification::centredLeft, 0.05f);
}

void RoutesList::refresh() { routes = ctx.proc.mod->routes(); first = jlimit (0, jmax (0, (int) routes.size() - 4), first); repaint(); }

void RoutesList::paint (Graphics& g)
{
    v2::text (g, pk ("RUTAS ACTIVAS · ", "ACTIVE ROUTES · ") + String (routes.size()), { 10, 5, 200, 16 }, Face::c600, 11.5f, col::cream, Justification::centredLeft, 0.04f);
    if (routes.size() > 4)
        v2::text (g, String (first + 1) + "-" + String (jmin (first + 4, (int) routes.size())) + u8 (" · RUEDITA"), { 130, 5, 130, 16 }, Face::c600, 11, col::soft, Justification::centredRight, 0.04f);
    if (routes.empty())
        v2::text (g, pk ("Arrastrá un MOD o un LFO a una perilla", "Drag a MOD or an LFO onto a knob"), { 10, 40, 250, 30 }, Face::c600, 12.5f, col::dim, Justification::centred, 0.02f);
    for (int i = first; i < jmin (first + 4, (int) routes.size()); ++i)
    {
        auto& r = routes[(size_t) i]; const float y = 24.0f + (float) (i - first) * 23.0f, cy = y + 12;
        const auto c = ModMatrix::sourceColour (r.source);
        g.setColour (c.withAlpha (0.3f)); g.fillEllipse (Rectangle<float> (14, 14).withCentre ({ 15, cy })); g.setColour (c); g.fillEllipse (Rectangle<float> (9, 9).withCentre ({ 15, cy }));
        const String s = ModMatrix::sourceName (r.source).removeCharacters (" ");
        v2::text (g, s, { 27, y, 40, 24 }, Face::c600, 11, col::dim, Justification::centredLeft, 0.04f);
        const float sx = 27 + textW (s, Face::c600, 11, 0.04f) + 5;
        g.setColour (col::dim); g.fillPath (arrow ({ sx, cy - 3, 5, 6 }, 1));
        g.setFont (font (Face::c700, 13, 0.03f)); g.setColour (col::cream);
        g.drawFittedText (ctx.nameOf (r.param), Rectangle<float> (sx + 10, y, 146 - sx - 10, 24).toNearestInt(), Justification::centredLeft, 1, 0.7f);
        Rectangle<float> bar (150, cy - 4, 56, 8);
        g.setColour (Colours::black); g.fillRoundedRectangle (bar, 4);
        const float w = std::abs (r.depth) * 28; g.setColour (c); g.fillRoundedRectangle (r.depth >= 0 ? bar.getCentreX() : bar.getCentreX() - w, bar.getY(), w, 8, 2);
        g.setColour (Colour (0xff5b4a30)); g.drawVerticalLine ((int) bar.getCentreX(), cy - 6, cy + 6);
        v2::text (g, (r.depth > 0 ? "+" : "") + String (roundToInt (r.depth * 100)) + "%", { 206, y, 40, 24 }, Face::c700, 13, col::mustardHi, Justification::centredRight, 0.02f);
        g.setColour (col::faint); g.drawLine (253, cy - 3.5f, 260, cy + 3.5f, 1.6f); g.drawLine (260, cy - 3.5f, 253, cy + 3.5f, 1.6f);
    }
}
void RoutesList::mouseDown (const MouseEvent& e)
{
    dragRow = -1; const int i = rowAt (e.position.y);
    if (i < 0 || i >= (int) routes.size()) return;
    ctx.proc.pushHistory();
    if (e.position.x > 248) { const auto r = routes[(size_t) i]; ctx.proc.mod->removeRoute (r.source, r.param); return; }
    if (e.position.x > 142) { dragRow = i; d0 = routes[(size_t) i].depth; }
}
void RoutesList::mouseDrag (const MouseEvent& e)
{
    if (dragRow < 0 || dragRow >= (int) routes.size()) return;
    const auto r = routes[(size_t) dragRow];
    ctx.proc.mod->setRoute (r.source, r.param, d0 + (float) e.getDistanceFromDragStartX() / (e.mods.isShiftDown() ? 400.0f : 80.0f));
}
void RoutesList::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) { first += w.deltaY > 0 ? -1 : 1; refresh(); }

void Dock::Counter::paint (Graphics& g) { g.setFont (font (Face::c600, 11, 0.04f)); g.setColour (col::soft); g.drawFittedText (t, getLocalBounds(), Justification::centred, 1, 0.75f); }

Dock::Dock (Context& c) : ctx (c), routes (c),
    tabSources (pk ("FUENTES Y RUTAS", "SOURCES & ROUTES"), Btn::Look::tab), tabMacros ("MACROS · MACRO LEARN", Btn::Look::tab),
    hide ("", Btn::Look::tab), learn ("MACRO LEARN", Btn::Look::big)
{
    tabMacros.setButtonText (u8 ("MACROS · MACRO LEARN"));
    setInterceptsMouseClicks (false, true);
    setBounds (0, 0, 1280, 800);
    const auto A = area();
    for (auto* p : { &sources, &macros }) { p->setInterceptsMouseClicks (false, true); p->setBounds (0, 0, 1280, 800); addAndMakeVisible (*p); }
    macros.setVisible (false);
    const float ox = A.getX() + 1, oy = A.getY() + 29;

    // fuentes: MOD A-D y LFO 1-2
    for (int i = 0; i < 6; ++i)
    {
        const bool l = i >= 4; const float x = ox + (l ? 500.0f + (float) (i - 4) * 234.0f : 10.0f + (float) i * 122.0f);
        auto& ch = chips[(size_t) i]; ch = std::make_unique<SourceChip> (i);
        ch->setBounds ((int) x + 8, (int) oy + 7, 66, 20); sources.addAndMakeVisible (*ch);
        KnobStyle s; s.size = 50; s.showLabel = false; s.accent = ModMatrix::sourceColour (i); s.label = ModMatrix::sourceName (i);
        auto k = std::make_unique<Knob> (ctx, ModMatrix::paramFor (i), s); k->place (x + (l ? 42 : 57), oy + 32); sources.addAndMakeVisible (*k); knobs.push_back (std::move (k));
        counters[(size_t) i].setBounds ((int) x + (l ? 2 : 4), (int) oy + 99, l ? 82 : 106, 15); counters[(size_t) i].setInterceptsMouseClicks (false, false); sources.addAndMakeVisible (counters[(size_t) i]);
        if (! l) continue;
        const int j = i - 4; const String n (j + 1);
        for (int q = 0; q < 2; ++q)
        {
            const String id = "lfo" + n + (q == 0 ? "_shape" : "_sync"); const size_t z = (size_t) (j * 2 + q);
            auto* prm = dynamic_cast<AudioParameterChoice*> (ctx.proc.state.getParameter (id));
            sel[z] = std::make_unique<Btn> ("", Btn::Look::sel); auto* b = sel[z].get();
            b->setBounds ((int) x + (q == 0 ? 88 : 156), (int) oy + 22, q == 0 ? 64 : 62, 24); b->getProperties().set ("help", id); sources.addAndMakeVisible (*b);
            selAtt[z] = std::make_unique<ParameterAttachment> (*prm, [this, b, prm, j] (float v) { b->setButtonText (i18n::tr (prm->choices[(int) v])); if (lfo[(size_t) j]) lfo[(size_t) j]->repaint(); }, nullptr);
            selAtt[z]->sendInitialUpdate();
            b->onClick = [b, prm, this, z]
            {
                PopupMenu m; m.setLookAndFeel (&b->getLookAndFeel());
                for (int k2 = 0; k2 < prm->choices.size(); ++k2) m.addItem (k2 + 1, i18n::tr (prm->choices[k2]), true, k2 == prm->getIndex());
                m.showMenuAsync (PopupMenu::Options().withTargetComponent (b), [this, z] (int r) { if (r > 0) selAtt[z]->setValueAsCompleteGesture ((float) (r - 1)); });
            };
        }
        lfo[(size_t) j] = std::make_unique<Scope>(); lfo[(size_t) j]->setBounds ((int) x + 88, (int) oy + 54, 130, 56); sources.addAndMakeVisible (*lfo[(size_t) j]);
        lfo[(size_t) j]->draw = [this, j] (Graphics& g, Rectangle<float> b) { paintLfo (g, b, j); };
    }
    routes.setBounds ((int) ox + 968, (int) oy, 270, 120); sources.addAndMakeVisible (routes);

    // las 8 macros
    const auto& mi = flipper::macros();
    for (int i = 0; i < 8; ++i)
    {
        const float x = ox + 10 + (float) i * 112;
        KnobStyle s; s.size = 46; s.label = i18n::tr (String::fromUTF8 (mi[(size_t) i].label)); s.gold = true; s.accent = col::mustard; s.macro = i; s.labelPx = 11.5f;
        auto k = std::make_unique<Knob> (ctx, ids::macro (i), s); k->place (x + 53, oy + 10); macros.addAndMakeVisible (*k);
        { const int fxOf[] = { 1, -1, 3, 2, 4, 5, -1, -1 }; if (fxOf[i] >= 0) { auto sw = std::make_unique<FxSwitch> (ctx, fxOf[i], *k); sw->setBounds ((int) x + 74, (int) oy + 2, 38, 18); macros.addAndMakeVisible (*sw); switches.push_back (std::move (sw)); } }
        knobs.push_back (std::move (k));
        assigns[(size_t) i].setBounds ((int) x + 4, (int) oy + 96, 98, 16); assigns[(size_t) i].setInterceptsMouseClicks (false, false); macros.addAndMakeVisible (assigns[(size_t) i]);
    }
    learn.px = 22; learn.setBounds ((int) ox + 914, (int) oy + 2, 140, 52); macros.addAndMakeVisible (learn);
    learn.onClick = [this] { ctx.setLearn (ctx.learn == 0 ? 1 : 0); };

    tabSources.setBounds ((int) A.getX() + 151, (int) A.getY() - 1, 116, 25); tabMacros.setBounds ((int) A.getX() + 271, (int) A.getY() - 1, 162, 25);
    hide.setBounds ((int) A.getRight() - 92, (int) A.getY() - 1, 76, 25);
    for (auto* b : { &tabSources, &tabMacros, &hide }) addAndMakeVisible (*b);
    tabSources.onClick = [this] { if (! open) setOpen (true); showMacros (false); };
    tabMacros.onClick = [this] { if (! open) setOpen (true); showMacros (true); };
    hide.onClick = [this] { setOpen (! open); };
    showMacros (false); routesChanged();
}

void Dock::showMacros (bool m)
{
    macrosOn = m; tabSources.setToggleState (! m, dontSendNotification); tabMacros.setToggleState (m, dontSendNotification);
    sources.setVisible (open && ! m); macros.setVisible (open && m);
    hide.setButtonText (open ? pk ("OCULTAR", "HIDE") : pk ("MOSTRAR", "SHOW"));
    updateTimer(); if (onStaticChanged) onStaticChanged();
}
void Dock::setOpen (bool o)
{
    open = o; const int y = open ? (int) area().getY() - 1 : 763;
    for (auto* b : { &tabSources, &tabMacros, &hide }) b->setTopLeftPosition (b->getX(), y);
    showMacros (macrosOn);
}

void Dock::routesChanged()
{
    int n[ModMatrix::numSources] {}; StringArray names[8];
    for (auto& r : ctx.proc.mod->routes()) { ++n[r.source]; if (ModMatrix::isMacro (r.source)) names[r.source - ModMatrix::macro1].add (ctx.nameOf (r.param)); }
    auto put = [] (Counter& c, const String& t) { if (c.t != t) { c.t = t; c.repaint(); } };
    for (int i = 0; i < 6; ++i) put (counters[(size_t) i], n[i] == 0 ? pk ("SIN DESTINOS", "NO TARGETS") : String (n[i]) + (n[i] == 1 ? pk (" DESTINO", " TARGET") : pk (" DESTINOS", " TARGETS")));
    const char* es[] = { "graves y peso", "corte de todos", "vibración interna", "ruido y grano", "estéreo", "reverb global", "ataque de todos", "liberación de todos" };
    const char* en[] = { "lows and weight", "every cutoff", "inner motion", "noise and grit", "stereo", "global reverb", "every attack", "every release" };
    for (int i = 0; i < 8; ++i) put (assigns[(size_t) i], names[i].isEmpty() ? pk (es[i], en[i]) : "+ " + names[i].joinIntoString (", "));
    routes.refresh(); updateTimer();
}

void Dock::learnChanged()
{
    learn.lit = ctx.learn != 0; learn.repaint();
    if (ctx.learn != 0) { if (! open) setOpen (true); showMacros (true); }
    updateTimer();
    if (ctx.learn == 0) for (auto* k : ctx.knobs) if (k->pulse > 0) { k->pulse = 0; k->repaint(); }
}

/** Un solo timer, a 10 cuadros por segundo, y solo si hay algo que se mueve y se ve. */
void Dock::updateTimer()
{
    const bool anyMod = ! ctx.proc.mod->routes().empty();
    const bool need = isShowing() && (ctx.learn != 0 || anyMod || (open && ! macrosOn));
    if (need && ! isTimerRunning()) startTimerHz (10);
    if (! need) stopTimer();
}

void Dock::timerCallback()
{
    if (! isShowing()) { stopTimer(); return; }
    for (int l = 0; l < 2; ++l)
    {
        const float p = ctx.proc.mod->lfoPhaseForUI (l);
        if (std::abs (p - phase[(size_t) l]) > 0.002f) { phase[(size_t) l] = p; if (lfo[(size_t) l]->isShowing()) lfo[(size_t) l]->repaint(); }   // si el DAW no procesa, no se repinta
    }
    pulseT += 0.6;
    for (auto* k : ctx.knobs)
    {
        if (k->isModulated() && k->isShowing()) k->animate();
        const bool t = (ctx.learn == 1 && k->canLearn()) || (ctx.learn == 2 && (k->style.macro >= 0 || k->id == ctx.learnParam));
        const float pl = t ? (float) (0.5 + 0.5 * std::sin (pulseT)) : 0.0f;
        if ((t || k->pulse > 0) && k->isShowing()) { k->pulse = pl; k->repaint(); }
    }
}

void Dock::paintLfo (Graphics& g, Rectangle<float> b, int l)
{
    const int sh = roundToInt (ctx.proc.state.getRawParameterValue ("lfo" + String (l + 1) + "_shape")->load());
    const auto c = ModMatrix::sourceColour (ModMatrix::lfo1 + l);
    static const float rnd[] = { 0.3f, -0.7f, 0.9f, -0.2f };
    auto fn = [sh] (float p) -> float
    {
        const float x = p - std::floor (p);
        switch (sh) { case 0: return std::sin (x * MathConstants<float>::twoPi); case 1: return 1 - 4 * std::abs (x - 0.5f); case 2: return 2 * x - 1; case 3: return x < 0.5f ? 1.0f : -1.0f; default: return rnd[(int) std::floor (p * 2) & 3]; }
    };
    drawWave (g, b, c, fn);
    // el punto recorre la onda con la fase real del LFO (en AZAR, con su valor real)
    const float ph = ctx.proc.mod->lfoPhaseForUI (l), v = sh == 4 ? ctx.proc.mod->sourceValue (ModMatrix::lfo1 + l) : fn (ph);
    const Point<float> p (b.getX() + 2 + (b.getWidth() - 4) * ph * 0.5f, b.getCentreY() - v * b.getHeight() * 0.36f);
    g.setColour (Colours::black); g.fillEllipse (Rectangle<float> (10, 10).withCentre (p)); g.setColour (c.brighter (0.4f)); g.fillEllipse (Rectangle<float> (7.5f, 7.5f).withCentre (p));
}

void Dock::drawStatic (Graphics& g)
{
    auto A = area();
    if (! open) { module (g, { A.getX(), 764, A.getWidth(), 28 }, pk ("MODULACIÓN", "MODULATION")); return; }
    module (g, A, pk ("MODULACIÓN", "MODULATION"));
    const float ox = A.getX() + 1, oy = A.getY() + 29;
    v2::text (g, macrosOn ? pk ("LAS MACROS SON LAS MISMAS DE JUGAR", "SAME MACROS AS IN PLAY") : pk ("ARRASTRÁ UNA FUENTE SOBRE CUALQUIER PERILLA", "DRAG A SOURCE ONTO ANY KNOB"),
          { A.getRight() - 420, A.getY() + 4, 318, 16 }, Face::c600, 11.5f, col::dim, Justification::centredRight, 0.05f);
    if (! macrosOn)
    {
        for (int i = 0; i < 4; ++i) inset (g, { ox + 10 + (float) i * 122, oy, 114, 120 });
        for (int i = 0; i < 2; ++i)
        {
            const float x = ox + 500 + (float) i * 234; inset (g, { x, oy, 226, 120 });
            v2::text (g, pk ("FORMA", "SHAPE"), { x + 88, oy + 5, 60, 14 }, Face::c600, 11, col::soft, Justification::centredLeft, 0.04f);
            v2::text (g, "TEMPO", { x + 156, oy + 5, 60, 14 }, Face::c600, 11, col::soft, Justification::centredLeft, 0.04f);
        }
        inset (g, { ox + 968, oy, 270, 120 });
        return;
    }
    for (int i = 0; i < 8; ++i) inset (g, { ox + 10 + (float) i * 112, oy, 106, 120 });
    g.setColour (col::cream2); g.setFont (font (Face::s500, 12.5f));
    const String st[] = { pk ("1. Tocá MACRO LEARN", "1. Press MACRO LEARN"), pk ("2. Tocá una perilla", "2. Press a knob"), pk ("3. Tocá una macro", "3. Press a macro") };
    for (int i = 0; i < 3; ++i) g.drawText (st[i], Rectangle<float> (ox + 1068, oy + 2 + (float) i * 17, 176, 17), Justification::centredLeft, false);
    g.setColour (col::soft); g.setFont (font (Face::c600, 11.5f, 0.03f));
    g.drawMultiLineText (pk ("Cada macro puede mover varias perillas. Al 50% no cambia nada; la cantidad se ajusta en RUTAS ACTIVAS.",
                             "Each macro can move several knobs. At 50% nothing changes; set the amount in ACTIVE ROUTES."), (int) ox + 914, (int) oy + 78, 318, Justification::left, 1.0f);
}

//============================================================================== pantalla DISENO
Image faceImage (int e, bool dim, int px)
{
    static std::map<int, Image> cache; auto& im = cache[px * 20 + e * 2 + (dim ? 1 : 0)];
    if (im.isValid()) return im;
    auto src = theme::image (engines()[(size_t) e].portrait);
    const int w = src.getWidth(), h = jmin (w, src.getHeight());
    im = shrink (src.getClippedImage ({ 0, jmax (0, jmin (w / 14, src.getHeight() - h)), w, h }), px, px);
    if (dim)
    {
        Image::BitmapData d (im, Image::BitmapData::readWrite);
        for (int y = 0; y < px; ++y) for (int x = 0; x < px; ++x)
        { auto c = d.getPixelColour (x, y); const auto l = (uint8) roundToInt (0.3f * c.getRed() + 0.59f * c.getGreen() + 0.11f * c.getBlue()); d.setPixelColour (x, y, c.interpolatedWith (Colour (l, l, l), 0.7f).withMultipliedBrightness (0.6f)); }
    }
    return im;
}
int realPx (Graphics& g, float s) { return roundToInt (s * jmax (0.1f, g.getInternalContext().getPhysicalPixelScaleFactor())); }

void DesignScreen::Tab::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (4);
    if (sel) { g.setColour (accentOf (e)); g.fillRoundedRectangle (b.expanded (4), 9); g.setColour (Colours::black); g.fillRoundedRectangle (b.expanded (2), 7.5f); }
    else { g.setColour (Colours::black); g.fillRoundedRectangle (b.expanded (1), 7); }
    { Graphics::ScopedSaveState s (g); Path c; c.addRoundedRectangle (b, 6); g.reduceClipRegion (c); g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImage (faceImage (e, ! sel && ! on, realPx (g, b.getWidth())), b); }
    if (on)
    {
        Rectangle<float> l (b.getRight() - 11, b.getY() + 3, 8, 8);
        g.setColour (Colour (0x66ff3a1a)); g.fillEllipse (l.expanded (3)); g.setColour (Colours::black); g.fillEllipse (l.expanded (1)); g.setColour (Colour (0xffff5a3a)); g.fillEllipse (l);
    }
}

void DesignScreen::LearnBar::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2, 2).withTrimmedBottom (2);
    g.setColour (Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (r.translated (0, 2), 16);
    g.setColour (col::mustard); g.fillRoundedRectangle (r, 16);
    const float bw = textW (b, Face::c700, 13.5f) + 18; auto br = r.reduced (6, 5).removeFromRight (bw);
    v2::text (g, t, r.withTrimmedLeft (16).withTrimmedRight (bw + 10), Face::c700, 14, col::ink, Justification::centredLeft, 0.04f);
    g.setColour (col::ink); g.fillRoundedRectangle (br, 10); v2::text (g, b, br, Face::c700, 13.5f, col::mustardHi);
}

DesignScreen::DesignScreen (Context& c) : dock (c), ctx (c), power ("", Btn::Look::swtch), reset (pk ("RESET MOTOR", "RESET ENGINE"), Btn::Look::small), back ("JUGAR", Btn::Look::small)
{
    setBounds (0, 0, 1280, 800); setInterceptsMouseClicks (false, true);
    for (int e = 0; e < numEngines; ++e)
    {
        auto& t = tabs[(size_t) e]; t.e = e; t.setBounds (20 + e * 47, 70, 50, 50); t.getProperties().set ("help", "ui:character_" + String (e)); addAndMakeVisible (t);
        t.onPick = [this] (int i, bool toggle)
        {
            if (toggle) if (auto* p = ctx.proc.state.getParameter (ids::engineOn (i))) { ctx.proc.pushHistory(); p->beginChangeGesture(); p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f); p->endChangeGesture(); }
            if (onEngine) onEngine (i);
        };
    }
    for (int e = 0; e < numEngines; ++e) { pages[(size_t) e] = e == 0 ? createKrokoPage (ctx) : createEnginePage2 (e, ctx); addChildComponent (*pages[(size_t) e]); pages[(size_t) e]->onStatic = [this, e] { if (e == engine && onStaticChanged) onStaticChanged(); }; }
    addAndMakeVisible (dock);
    power.setClickingTogglesState (true); power.setBounds (962, 82, 118, 26); reset.setBounds (1088, 77, 96, 37); back.setBounds (1190, 77, 74, 37); back.icon = 2;
    back.setButtonText (i18n::tr ("JUGAR"));
    for (auto* b : { &power, &reset, &back }) addAndMakeVisible (*b);
    reset.onClick = [this] { resetEngine(); }; back.onClick = [this] { if (onBack) onBack(); };
    addChildComponent (learnBar); learnBar.onButton = [this] { ctx.setLearn (0); };
    dock.onStaticChanged = [this] { if (onStaticChanged) onStaticChanged(); };
    for (auto& ch : dock.chips)
    {
        auto go = [this] (int s, const MouseEvent& e, bool drop) { dragTo (s, getLocalPoint (e.eventComponent, e.mouseDownPosition), getLocalPoint (e.eventComponent, e.position), drop); };
        ch->onDrag = [go] (int s, const MouseEvent& e) { go (s, e, false); }; ch->onDrop = [go] (int s, const MouseEvent& e) { go (s, e, true); };
    }
    setEngine (0);
}

void DesignScreen::setEngine (int e)
{
    if (auto* p = page()) p->setVisible (false);
    engine = e; if (auto* p = page()) p->setVisible (true);
    powerAtt = nullptr; power.accent = accentOf (e);
    powerAtt = std::make_unique<ButtonParameterAttachment> (*ctx.proc.state.getParameter (ids::engineOn (e)), power, nullptr);
    power.getProperties().set ("help", ids::engineOn (e));
    engineStates(); dock.routesChanged(); if (onStaticChanged) onStaticChanged();
}

void DesignScreen::engineStates()
{
    for (int e = 0; e < numEngines; ++e)
    {
        auto& t = tabs[(size_t) e]; const bool on = ctx.proc.state.getParameter (ids::engineOn (e))->getValue() > 0.5f;
        if (t.on != on || t.sel != (e == engine)) { t.on = on; t.sel = e == engine; t.repaint(); }
    }
}

void DesignScreen::resetEngine()
{
    ctx.proc.pushHistory();
    const String pre = String (engines()[(size_t) engine].id) + "_";
    for (auto* p : ctx.proc.getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*> (p); r && r->getParameterID().startsWith (pre) && r->getParameterID() != ids::engineOn (engine))
        { r->beginChangeGesture(); r->setValueNotifyingHost (r->getDefaultValue()); r->endChangeGesture(); }
}

void DesignScreen::routesChanged() { for (auto* k : ctx.knobs) k->setRoutes(); dock.routesChanged(); if (auto* p = page()) p->routesChanged(); }

void DesignScreen::learnChanged()
{
    dock.learnChanged(); learnBar.setVisible (ctx.learn != 0);
    if (ctx.learn == 1) { learnBar.t = pk ("MACRO LEARN · 1/2 · TOCÁ LA PERILLA QUE QUERÉS ASIGNAR", "MACRO LEARN · 1/2 · PRESS THE KNOB YOU WANT TO ASSIGN"); learnBar.b = pk ("LISTO", "DONE"); }
    if (ctx.learn == 2) { learnBar.t = u8 ("MACRO LEARN · 2/2 · ") + ctx.nameOf (ctx.learnParam) + pk (": ELEGÍ UNA MACRO", ": PICK A MACRO"); learnBar.b = pk ("CANCELAR", "CANCEL"); }
    const int w = roundToInt (textW (learnBar.t, Face::c700, 14, 0.04f) + textW (learnBar.b, Face::c700, 13.5f) + 66);
    learnBar.setBounds (640 - w / 2, 603, w, 36); learnBar.toFront (false); learnBar.repaint();
}

Knob* DesignScreen::knobAt (Point<int> p)
{
    for (auto* k : ctx.knobs)
        if (onScreen (*k) && k->canLearn() && getLocalArea (k, k->getLocalBounds()).toFloat().contains (p.toFloat()) && k->hitTest (k->getLocalPoint (this, p).x, k->getLocalPoint (this, p).y)) return k;
    return nullptr;
}

void DesignScreen::dragTo (int s, Point<float> a, Point<float> b, bool drop)
{
    auto* k = knobAt (b.toInt());
    if (target != k || drop)
    {
        if (target) { target->dropTarget = false; target->repaint(); }
        target = drop ? nullptr : k;
        if (target) { target->dropTarget = true; target->dropColour = ModMatrix::sourceColour (s); target->repaint(); }
    }
    dragSource = drop ? -1 : s; dragA = a; dragB = b; repaint();
    if (drop && k != nullptr && ctx.proc.mod->depthOf (s, k->id) == 0.0f) { ctx.proc.pushHistory(); ctx.proc.mod->setRoute (s, k->id, 0.25f); }
}

void DesignScreen::paintOverChildren (Graphics& g)
{
    if (dragSource < 0) return;
    const auto c = ModMatrix::sourceColour (dragSource);
    Path p; p.startNewSubPath (dragA); p.quadraticTo ({ (dragA.x + dragB.x) * 0.5f, jmin (dragA.y, dragB.y) - 60 }, dragB);
    g.setColour (Colours::black.withAlpha (0.6f)); g.strokePath (p, PathStrokeType (6, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (c); g.strokePath (p, PathStrokeType (3, PathStrokeType::curved, PathStrokeType::rounded)); g.fillEllipse (Rectangle<float> (12, 12).withCentre (dragB));
    String t = ModMatrix::sourceName (dragSource); if (target) t << "  >  " << ctx.nameOf (target->id);
    Rectangle<float> r (dragB.x + 12, dragB.y + 10, textW (t, Face::c700, 13) + 18, 22);
    g.setColour (Colour (0xf00c0806)); g.fillRoundedRectangle (r, 6); g.setColour (c); g.drawRoundedRectangle (r, 6, 1.2f); v2::text (g, t, r, Face::c700, 13, col::cream);
}

void DesignScreen::drawStatic (Graphics& g)
{
    Rectangle<float> tb (16, 68, 432, 54); g.setColour (Colour (0xff0a0705)); g.fillRoundedRectangle (tb, 7); g.setColour (col::line); g.drawRoundedRectangle (tb.reduced (0.5f), 7, 1);
    static const char* orig[] = { "Moog Minimoog Model D · 1970", "Sequential Prophet-5 · 1978", "Roland Jupiter-8 · 1981", "Roland Juno-60 / 106 · 1982-84", "Yamaha CS-80 · 1977", "Yamaha DX7 · 1983", "Korg M1 · 1988", "ARP 2600 · 1971", "EMS VCS3 · 1969" };
    const auto& in = engines()[(size_t) engine]; const String name = u8 (in.character);
    const float w = textW (name, Face::bebas, 38, 0.04f);
    v2::text (g, name, { 462, 77, w + 8, 40 }, Face::bebas, 38, Colours::black, Justification::centredLeft, 0.04f); v2::text (g, name, { 462, 75, w + 8, 40 }, Face::bebas, 38, accentOf (engine), Justification::centredLeft, 0.04f);
    const float x = 462 + w + 12;
    const String mt = i18n::tr ("MOTOR") + " " + in.technical + u8 (" · ") + i18n::tr (u8 (identityFor (engine).subtitle));
    v2::text (g, mt, { x, 77, 955 - x, 18 }, Face::c700, jmin (14.0f, 13.6f * (950 - x) / textW (mt, Face::c700, 14, 0.06f)), col::cream, Justification::centredLeft, 0.06f);
    v2::text (g, pk ("Inspirado en ", "Inspired by ") + u8 (orig[engine]), { x, 96, 955 - x, 16 }, Face::c600, 12, col::soft, Justification::centredLeft, 0.05f);
    page()->drawStatic (g);
    dock.drawStatic (g);
}
}
