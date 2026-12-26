#include "Design2.h"
#include <complex>
#include "../DSP/Engines.h"
#include "../Help/I18n.h"
#include "../Help/Help.h"

/** DISENO de los ocho motores que siguen a KROKO. Solo controles que existen en cada motor. */
namespace flipper::v2
{
using namespace juce;
static String u8 (const char* s) { return String::fromUTF8 (s); }
static String pk (const char* a, const char* b) { return i18n::pick (a, b); }

//============================================================================== controles que no son perillas
/** Avisa cuando cambia cualquiera de los parametros que mira (para las pantallas verdes). */
struct Watch
{
    Watch (Context& c, const StringArray& ids, std::function<void()> f)
    { for (auto& i : ids) a.push_back (std::make_unique<ParameterAttachment> (*c.proc.state.getParameter (i), [f] (float) { f(); }, nullptr)); }
    std::vector<std::unique_ptr<ParameterAttachment>> a;
};

struct Control : Component
{
    Control (Context& c, const String& pid) : ctx (c), id (pid), param (*c.proc.state.getParameter (pid)),
        att (param, [this] (float v) { index = roundToInt (v) - base; repaint(); if (onChange) onChange(); }, nullptr)
    {
        if (auto* n = dynamic_cast<AudioParameterInt*> (&param)) { base = n->getRange().getStart(); count = n->getRange().getLength() + 1; }
        else if (auto* ch = dynamic_cast<AudioParameterChoice*> (&param)) { options = ch->choices; count = options.size(); }
        else count = 2;
        att.sendInitialUpdate(); getProperties().set ("help", pid); setMouseCursor (MouseCursor::PointingHandCursor);
    }
    void choose (int i) { if (ctx.learn == 0 && i != index) { ctx.proc.pushHistory(); att.setValueAsCompleteGesture ((float) (i + base)); } }
    Context& ctx; const String id; RangedAudioParameter& param;
    int index = 0, base = 0, count = 2; StringArray options; Colour accent; std::function<void()> onChange;
    ParameterAttachment att;
};

/** Boton de plastico claro con LED rojo (estilo Prophet). */
struct Push : Control
{
    Push (Context& c, const String& pid, const String& l) : Control (c, pid), label (l) {}
    void mouseDown (const MouseEvent& e) override { if (! e.mods.isPopupMenu()) choose (1 - index); }
    void paint (Graphics& g) override
    {
        const float cx = (float) getWidth() * 0.5f; Rectangle<float> b (cx - 19, 0, 38, 26);
        g.setColour (Colours::black); g.fillRoundedRectangle (b.translated (0, 3), 4);
        g.setGradientFill (ColourGradient::vertical (Colour (0xffe7e1d3), 0, Colour (0xffa9a294), 26)); g.fillRoundedRectangle (b, 4);
        g.setColour (Colours::black.withAlpha (0.25f)); g.fillRect (b.withTop (24).reduced (2, 0));
        Rectangle<float> l (cx - 4.5f, 5, 9, 9);
        if (index) { g.setColour (Colour (0x55ff3a1a)); g.fillEllipse (l.expanded (4)); }
        g.setColour (Colour (index ? 0xffe8351f : 0xff3a0d0a)); g.fillEllipse (l);
        if (index) { g.setColour (Colour (0xffffa58a)); g.fillEllipse (l.reduced (2.6f).translated (-0.6f, -0.8f)); }
        g.setFont (font (Face::c700, 12, 0.05f)); g.setColour (index ? col::cream : col::cream2);
        g.drawFittedText (label, Rectangle<int> (0, 31, getWidth(), 15), Justification::centred, 1, 0.75f);
    }
    String label;
};

/** Selector con LED por opcion: en columna o en fila. */
struct Seg : Control
{
    Seg (Context& c, const String& pid, bool vert) : Control (c, pid), vertical (vert) {}
    Rectangle<float> cell (int i) const
    {
        const float w = (float) getWidth(), h = (float) getHeight(), n = (float) count;
        return vertical ? Rectangle<float> (0, h * (float) i / n, w, h / n - 3) : Rectangle<float> (w * (float) i / n, 0, w / n - 3, h);
    }
    void mouseDown (const MouseEvent& e) override { if (! e.mods.isPopupMenu()) for (int i = 0; i < count; ++i) if (cell (i).expanded (1.5f).contains (e.position)) { choose (i); return; } }
    void paint (Graphics& g) override
    {
        for (int i = 0; i < count; ++i)
        {
            const auto r = cell (i); const bool on = i == index;
            g.setGradientFill (ColourGradient::vertical (Colour (on ? 0xff2f2113 : 0xff150e09), r.getY(), Colour (on ? 0xff1b120a : 0xff0c0805), r.getBottom())); g.fillRoundedRectangle (r, 4);
            g.setColour (on ? accent.withAlpha (0.85f) : col::line); g.drawRoundedRectangle (r.reduced (0.5f), 4, 1);
            const bool led = r.getWidth() > 44; Rectangle<float> l (r.getX() + 7, r.getCentreY() - 3.5f, 7, 7);
            if (led) { if (on) { g.setColour (accent.withAlpha (0.3f)); g.fillEllipse (l.expanded (3)); } g.setColour (on ? accent : Colour (0xff33261a)); g.fillEllipse (l); }
            g.setFont (font (Face::c700, 12, 0.03f)); g.setColour (on ? col::mustardHi : col::cream2);
            g.drawFittedText (i18n::tr (options[i]), (led ? r.withTrimmedLeft (18).withTrimmedRight (3) : r).toNearestInt(), led && vertical ? Justification::centredLeft : Justification::centred, 1, 0.7f);
        }
    }
    bool vertical;
};

/** Lista larga en pantalla verde con flechas (muestras del M1). */
struct Lcd2 : Control
{
    using Control::Control;
    void mouseDown (const MouseEvent& e) override { if (! e.mods.isPopupMenu()) choose ((index + (e.x < getWidth() / 2 ? count - 1 : 1)) % count); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override { choose (jlimit (0, count - 1, index + (w.deltaY > 0 ? -1 : 1))); }
    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat(); scopeFrame (g, b); g.setColour (Colour (0xff9bb860));
        g.fillPath (arrow ({ 12, b.getCentreY() - 5, 9, 10 }, 0)); g.fillPath (arrow ({ b.getRight() - 21, b.getCentreY() - 5, 9, 10 }, 1));
        v2::text (g, String (index + 1).paddedLeft ('0', 2) + "  " + i18n::tr (options[index]), b, Face::c700, 16, Colour (0xffd6f08a));
    }
};

/** Muestras del M1: las 11 de siempre y las 16 nuevas en una sola lista (son dos parametros por dentro). */
struct Samples2 : Component
{
    Samples2 (Context& c, const String& source) : ctx (c),
        wave (*c.proc.state.getParameter (source + "wave"), [this] (float v) { w = roundToInt (v); repaint(); }, nullptr),
        extra (*c.proc.state.getParameter (source + "extra"), [this] (float v) { x = roundToInt (v); repaint(); }, nullptr)
    { names = dsp::M1Engine::sampleNames(); names.addArray (dsp::M1Engine::extraNames()); getProperties().set ("help", source + "wave"); setMouseCursor (MouseCursor::PointingHandCursor); wave.sendInitialUpdate(); extra.sendInitialUpdate(); }
    static constexpr int orig = dsp::M1Engine::numOriginal;
    int index() const { return x > 0 ? orig - 1 + x : w; }
    void choose (int i)
    {
        if (ctx.learn != 0 || i == index()) return; ctx.proc.pushHistory();
        if (i < orig) { extra.setValueAsCompleteGesture (0); wave.setValueAsCompleteGesture ((float) i); } else extra.setValueAsCompleteGesture ((float) (i - orig + 1));
    }
    void mouseDown (const MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) return; const int n = names.size(); if (e.x < 40 || e.x > getWidth() - 40) { choose ((index() + (e.x < 40 ? n - 1 : 1)) % n); return; }
        PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); for (int i = 0; i < n; ++i) { if (i == 0) m.addSectionHeader (pk ("LAS DE SIEMPRE", "ORIGINALS")); if (i == orig) { m.addColumnBreak(); m.addSectionHeader (pk ("NUEVAS", "NEW")); } m.addItem (i + 1, i18n::tr (names[i]), true, i == index()); }
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [z = SafePointer<Samples2> (this)] (int r) { if (z && r > 0) z->choose (r - 1); });
    }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override { choose (jlimit (0, names.size() - 1, index() + (d.deltaY > 0 ? -1 : 1))); }
    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat(); scopeFrame (g, b); g.setColour (Colour (0xff9bb860)); g.fillPath (arrow ({ 12, b.getCentreY() - 5, 9, 10 }, 0)); g.fillPath (arrow ({ b.getRight() - 21, b.getCentreY() - 5, 9, 10 }, 1));
        v2::text (g, String (index() + 1).paddedLeft ('0', 2) + "  " + i18n::tr (names[index()]), b, Face::c700, 16, Colour (0xffd6f08a));
    }
    Context& ctx; StringArray names; int w = 0, x = 0; ParameterAttachment wave, extra;
};

//============================================================================== base de las paginas
class Page2 : public EnginePage2
{
public:
    Page2 (Context& c, int e) : EnginePage2 (c), pre (String (engines()[(size_t) e].id) + "_"), acc (accentOf (e)) {}
    StringArray extraParams() const override { return extras; }
    void drawStatic (Graphics& g) override
    {
        for (auto& m : mods) module (g, m.r, m.t);
        for (auto& l : lines) { g.setColour (Colour (0x30c89a4c)); g.fillRect (l); }
        for (auto& t : texts) v2::text (g, t.t, t.r, Face::c700, t.px, t.c, t.j, 0.06f);
    }
    void routesChanged() override { for (auto* s : filterScopes) s->repaint(); }
    Rectangle<float> moduleAt (Point<float> p) const override { for (auto& m : mods) if (m.r.contains (p)) return m.r; return {}; }

protected:
    struct M { Rectangle<float> r; String t; }; struct T { String t; Rectangle<float> r; float px; Colour c; Justification j; };
    const String pre; const Colour acc;
    std::vector<M> mods; std::vector<T> texts; std::vector<Rectangle<float>> lines; StringArray extras;
    std::vector<std::unique_ptr<Component>> owned; std::vector<std::unique_ptr<Watch>> watches; std::vector<Scope*> filterScopes;

    float raw (const String& s) const { return ctx.proc.state.getRawParameterValue (pre + s)->load(); }
    float norm (const String& s) const { return ctx.proc.state.getParameter (pre + s)->getValue(); }
    static String full (const String& pre, const String& s) { return s.startsWithChar ('=') ? s.substring (1) : pre + s; }   // "=arp_on": id global

    void mod (float x, float y, float w, float h, const String& t) { mods.push_back ({ { x, y, w, h }, t }); }
    void lab (const String& t, float cx, float y, float px = 11.5f, Colour c = col::dim) { texts.push_back ({ t, Rectangle<float> (180, 16).withCentre ({ cx, y }), px, c, Justification::centred }); }
    Knob& K (const String& s, float cx, float y, float size, const String& label, const String& shortName = {}, bool bip = false)
    {
        KnobStyle st; st.size = size; st.label = i18n::tr (label); st.shortName = shortName.isEmpty() ? st.label : i18n::tr (shortName); st.accent = acc; st.bipolar = bip; if (size < 50) st.labelPx = 11.5f;
        return knob (full (pre, s).toRawUTF8(), cx, y, st);
    }
    template <class C> C& put (std::unique_ptr<C> c, Rectangle<float> r) { c->setBounds (r.toNearestInt()); addAndMakeVisible (*c); auto& ref = *c; owned.push_back (std::move (c)); return ref; }
    Push& P (const String& s, float cx, float y, const String& l) { extras.add (full (pre, s)); auto& p = put (std::make_unique<Push> (ctx, full (pre, s), i18n::tr (l)), { cx - 36, y, 72, 48 }); p.accent = acc; return p; }
    Seg& S (const String& s, Rectangle<float> r, bool vertical = true) { extras.add (full (pre, s)); auto& q = put (std::make_unique<Seg> (ctx, full (pre, s), vertical), r); q.accent = acc; return q; }
    Scope& G (Rectangle<float> r, const StringArray& ids, std::function<void (Graphics&, Rectangle<float>)> d)
    {
        auto& sc = scope (r); sc.draw = std::move (d); StringArray f; for (auto& i : ids) f.add (pre + i);
        watches.push_back (std::make_unique<Watch> (ctx, f, [&sc] { sc.repaint(); })); return sc;
    }
    void filterScope (Rectangle<float> r, const String& cut, const String& res, std::function<FilterType()> type, float fixedRes = 0, const StringArray& more = {})
    {
        StringArray ids { cut }; if (res.isNotEmpty()) ids.add (res); ids.addArray (more);
        filterScopes.push_back (&G (r, ids, [this, cut, res, type, fixedRes] (Graphics& g, Rectangle<float> b)
        { String cap; const auto bands = filterBands (ctx, pre + cut, cap); drawFilter (g, b, acc, type(), raw (cut), res.isEmpty() ? fixedRes : raw (res), bands); scopeCap (g, cap); }));
    }
    /** Modulo de envolvente con su curva: ids en orden A D S R. */
    void env (float x, float w, const String& title, const String& who, const StringArray& ids, float y = 400)
    {
        mod (x, y, w, 216, title);
        G ({ x + 13, y + 23, w - 24, 64 }, ids, [this, ids] (Graphics& g, Rectangle<float> b) { drawAdsr (g, b, acc, norm (ids[0]), norm (ids[1]), norm (ids[2]), norm (ids[3])); });
        const String l[] = { "ATAQUE", u8 ("CAÍDA"), u8 ("SOSTÉN"), u8 ("LIBERACIÓN") }; const float step = (w - 24) / 4;
        for (int i = 0; i < 4; ++i) K (ids[i], x + 13 + step * ((float) i + 0.5f), y + 101, w < 280 ? 48.0f : 54.0f, l[i], who + " " + i18n::tr (l[i]));
    }
    /** El arpegiador es global: se maneja desde PITER y NO JUNA, como en las maquinas originales. */
    void arp()
    {
        mod (1030, 136, 234, 250, pk ("ARPEGIADOR · GLOBAL", "ARPEGGIATOR · GLOBAL"));
        P ("=arp_on", 1072, 164, "ARP"); S ("=arp_mode", { 1112, 162, 140, 92 });
        lab (pk ("VALOR", "RATE"), 1112, 268); S ("=arp_rate", { 1042, 278, 212, 24 }, false);
        lab (pk ("OCTAVAS", "OCTAVES"), 1080, 318); S ("=arp_oct", { 1042, 328, 84, 26 }, false);
        K ("=arp_gate", 1200, 312, 38, "GATE", "ARP GATE");
    }
    static float pulse (float ph, float pw) { ph -= std::floor (ph); return ph < pw ? 1.0f : -1.0f; }
};
static FilterType ladderType() { return FilterType::ladder; }

//============================================================================== PROFETA (Prophet-5)
struct ProfetaPage : Page2
{
    Bar bars[3];
    explicit ProfetaPage (Context& c) : Page2 (c, 1)
    {
        mod (16, 136, 214, 250, "POLY-MOD"); K ("pm_env", 73, 167, 56, "ENV FILTRO", "POLY-MOD ENV"); K ("pm_oscb", 173, 167, 56, "OSC B", "POLY-MOD OSC B");
        lab (pk ("DESTINOS", "TARGETS"), 124, 272); P ("pm_freqa", 83, 290, pk ("FREC A", "FREQ A")); P ("pm_filter", 163, 290, "FILTRO");
        mod (242, 136, 220, 250, pk ("OSCILADOR A", "OSCILLATOR A")); P ("a_saw", 287, 167, "SIERRA"); P ("a_pulse", 347, 167, "PULSO"); K ("a_pw", 415, 161, 52, "ANCHO", "OSC A ANCHO");
        G ({ 255, 267, 196, 106 }, { "a_saw", "a_pulse", "a_pw" }, [this] (Graphics& g, Rectangle<float> b)
        { const bool s = raw ("a_saw") > .5f, q = raw ("a_pulse") > .5f; const float pw = raw ("a_pw"); drawWave (g, b, acc, [=] (float p) { return ((s ? waveAt (2, p) : 0) + (q ? pulse (p, pw) : 0)) / (s && q ? 2.0f : 1.0f); }); scopeCap (g, "OSC A"); });
        mod (474, 136, 330, 250, pk ("OSCILADOR B", "OSCILLATOR B")); K ("b_semi", 531, 165, 56, "SEMITONOS", "OSC B SEMITONOS", true); K ("b_fine", 631, 165, 56, "FINO", "OSC B FINO", true); K ("b_pw", 737, 165, 56, "ANCHO", "OSC B ANCHO");
        P ("b_saw", 525, 290, "SIERRA"); P ("b_tri", 589, 290, u8 ("TRIÁNGULO")); P ("b_pulse", 653, 290, "PULSO"); lines.push_back ({ 697, 282, 1, 66 }); P ("sync", 747, 290, "SYNC");
        mod (816, 136, 220, 250, pk ("MEZCLADOR", "MIXER"));
        const char* m[] = { "mix_a", "mix_b", "noise" }; const char* l[] = { "OSC A", "OSC B", "RUIDO" };
        for (int j = 0; j < 3; ++j)
        {
            const float x = 859.0f + (float) j * 68; auto& k = K (m[j], x, 165, 50, l[j], pk ("MEZCLA ", "MIX ") + i18n::tr (l[j]));
            bars[j].c = acc; bars[j].v = k.value(); bars[j].setBounds ((int) x - 9, 268, 18, 104); addAndMakeVisible (bars[j]); k.onChange = [this, j, &k] { bars[j].v = k.value(); bars[j].repaint(); };
        }
        mod (1048, 136, 216, 250, pk ("VOCES", "VOICES")); K ("glide", 1105, 165, 56, "GLIDE"); K ("uni_detune", 1209, 165, 56, pk ("DESAFINAR", "DETUNE")); P ("unison", 1157, 290, u8 ("UNÍSONO"));
        mod (16, 400, 480, 216, pk ("FILTRO · 24 DB", "FILTER · 24 DB")); filterScope ({ 31, 423, 452, 64 }, "cutoff", "res", ladderType);
        K ("cutoff", 89, 497, 80, "CORTE"); K ("res", 201, 505, 58, "RESONANCIA"); K ("fenv", 307, 505, 58, "ENVOLVENTE"); K ("kbd", 413, 505, 58, "TECLADO");
        env (508, 300, pk ("ENVOLVENTE DEL FILTRO", "FILTER ENVELOPE"), pk ("FILTRO", "FILTER"), { "f_attack", "f_decay", "f_sustain", "f_release" });
        env (820, 300, pk ("ENVOLVENTE DE VOLUMEN", "AMP ENVELOPE"), pk ("VOLUMEN", "AMP"), { "a_attack", "a_decay", "a_sustain", "a_release" });
        mod (1132, 400, 132, 216, "LFO"); K ("lfo_rate", 1169, 427, 42, "VELOC.", "LFO VELOC."); K ("lfo_freq", 1227, 427, 42, pk ("FREC", "FREQ"), pk ("LFO A FREC", "LFO TO FREQ")); K ("lfo_pw", 1169, 517, 42, "ANCHO", pk ("LFO A ANCHO", "LFO TO WIDTH")); K ("lfo_filter", 1227, 517, 42, "FILTRO", pk ("LFO A FILTRO", "LFO TO FILTER"));
    }
};

//============================================================================== PITER (Jupiter-8)
struct PiterPage : Page2
{
    explicit PiterPage (Context& c) : Page2 (c, 2)
    {
        auto vco = [this] (int n, float x, float w)
        {
            const String v ("vco" + String (n)); mod (x, 136, w, 250, "VCO " + String (n));
            lab (pk ("FORMA", "WAVE"), x + 58, 166); S (v + "_wave", { x + 14, 176, 88, 100 }); lab (pk ("PIES", "FEET"), x + 146, 166); S (v + "_range", { x + 112, 176, 68, 100 });
            StringArray ids { v + "_wave" }; ids.add ("pw");
            G ({ x + 14, 292, 166, 80 }, ids, [this, n, v] (Graphics& g, Rectangle<float> b)
            {
                const int k = (int) raw (v + "_wave"); const float pw = raw ("pw"); auto r = std::make_shared<Random> (5);
                drawWave (g, b, acc, [=] (float p) { if (n == 1) return k == 0 ? waveAt (0, p) : (k == 1 ? waveAt (2, p) : pulse (p, k == 2 ? pw : 0.5f)); return k == 0 ? waveAt (6, p) : (k == 1 ? waveAt (2, p) : (k == 2 ? pulse (p, pw) : r->nextFloat() * 2 - 1)); });
                scopeCap (g, "VCO " + String (n));
            });
        };
        vco (1, 16, 196); vco (2, 224, 284); K ("vco2_fine", 456, 168, 56, "FINO", "VCO 2 FINO", true); P ("sync", 456, 300, "SYNC");
        mod (520, 136, 220, 250, pk ("MEZCLA · CROSS MOD", "MIX · CROSS MOD")); K ("mix", 576, 164, 56, "VCO 1 / 2", pk ("MEZCLA VCO 1 / 2", "VCO 1 / 2 MIX"), true); K ("cross", 684, 164, 56, "CROSS MOD"); K ("pw", 576, 274, 56, "ANCHO"); K ("lfo_pwm", 684, 274, 56, "LFO PWM");
        mod (752, 136, 266, 250, "LFO"); lab (pk ("ONDA", "SHAPE"), 812, 166); S ("lfo_wave", { 766, 176, 94, 125 });
        G ({ 766, 312, 94, 60 }, { "lfo_wave" }, [this] (Graphics& g, Rectangle<float> b)
        { const int k = (int) raw ("lfo_wave"); static const float r[] = { .3f, -.7f, .9f, -.2f }; drawWave (g, b, acc, [k] (float p) { return k == 0 ? waveAt (6, p) : (k == 1 ? waveAt (0, p) : (k == 2 ? waveAt (2, p) : (k == 3 ? waveAt (3, p) : r[(int) std::floor (p * 2) & 3]))); }); });
        K ("lfo_rate", 939, 164, 56, "VELOC.", "LFO VELOC."); K ("lfo_vco", 906, 276, 50, "A VCO", pk ("LFO A VCO", "LFO TO VCO")); K ("lfo_vcf", 975, 276, 50, "A VCF", pk ("LFO A VCF", "LFO TO VCF"));
        arp();
        mod (16, 400, 540, 216, pk ("FILTRO · VCF", "FILTER · VCF"));
        filterScope ({ 31, 423, 380, 64 }, "cutoff", "res", [this] { return raw ("slope") > .5f ? FilterType::ladder : FilterType::lp2; }, 0, { "slope" }); S ("slope", { 424, 427, 118, 58 });
        K ("cutoff", 80, 497, 80, "CORTE"); K ("res", 181, 505, 58, "RESONANCIA"); K ("env_amt", 277, 505, 58, "ENV-1", pk ("ENV-1 AL FILTRO", "ENV-1 TO FILTER")); K ("kbd", 373, 505, 58, "TECLADO"); K ("hpf", 477, 505, 58, "HPF");
        env (568, 278, "ENV-1 · " + i18n::tr ("FILTRO"), "ENV-1", { "e1_attack", "e1_decay", "e1_sustain", "e1_release" }); env (858, 278, "ENV-2 · VCA", "ENV-2", { "e2_attack", "e2_decay", "e2_sustain", "e2_release" });
        mods[mods.size() - 2].t = u8 ("ENV-1 · ") + i18n::tr ("FILTRO"); mods.back().t = u8 ("ENV-2 · VCA");
        mod (1148, 400, 116, 216, pk ("TECLADO", "KEYBOARD")); S ("zone", { 1160, 427, 92, 78 }); K ("split", 1206, 519, 48, "SPLIT");
    }
};

//============================================================================== NO JUNA (Juno-60 / 106)
struct JunaPage : Page2
{
    explicit JunaPage (Context& c) : Page2 (c, 3)
    {
        mod (16, 136, 494, 250, "DCO"); lab (pk ("PIES", "FEET"), 62, 166); S ("range", { 30, 176, 68, 78 });
        P ("saw", 140, 176, "SIERRA"); P ("pulse", 208, 176, "PULSO"); lab ("PWM", 174, 240); S ("pwm_src", { 108, 250, 136, 26 }, false);
        G ({ 30, 288, 214, 84 }, { "saw", "pulse", "pw", "sub", "noise" }, [this] (Graphics& g, Rectangle<float> b)
        {
            const bool s = raw ("saw") > .5f, q = raw ("pulse") > .5f; const float pw = 0.5f - 0.45f * raw ("pw"), sb = raw ("sub"), nz = raw ("noise"); auto r = std::make_shared<Random> (5);
            drawWave (g, b, acc, [=] (float p) { return ((s ? waveAt (2, p) : 0) + (q ? pulse (p, pw) : 0) + sb * pulse (p * 0.5f, 0.5f) + nz * (r->nextFloat() * 2 - 1)) / jmax (1.0f, (s ? 1.0f : 0.0f) + (q ? 1.0f : 0.0f) + sb + nz); });
            scopeCap (g, pk ("DCO + SUB + RUIDO", "DCO + SUB + NOISE"));
        });
        K ("pw", 302, 166, 58, "ANCHO"); K ("lfo_dco", 392, 166, 58, "LFO", pk ("LFO AL DCO", "LFO TO DCO")); K ("sub", 302, 276, 58, "SUB"); K ("noise", 392, 276, 58, "RUIDO"); K ("level", 470, 220, 50, "NIVEL");
        mod (522, 136, 112, 250, "LFO"); K ("lfo_rate", 578, 166, 58, "VELOC.", "LFO VELOC."); K ("lfo_delay", 578, 276, 58, "RETARDO", "LFO RETARDO");
        mod (646, 136, 120, 250, pk ("HPF", "HPF")); lab (pk ("PASAALTOS", "HIGH PASS"), 706, 166); S ("hpf", { 662, 178, 88, 190 });
        mod (778, 136, 240, 250, "CHORUS"); S ("chorus", { 794, 170, 208, 150 }); texts.push_back ({ pk ("EL ESTÉREO CLÁSICO DEL JUNO", "THE CLASSIC JUNO STEREO"), { 794, 336, 208, 18 }, 11.5f, col::soft, Justification::centred });
        arp();
        mod (16, 400, 560, 216, pk ("FILTRO · 24 DB", "FILTER · 24 DB")); filterScope ({ 31, 423, 532, 64 }, "cutoff", "res", ladderType);
        K ("cutoff", 89, 497, 80, "CORTE"); K ("res", 213, 505, 58, "RESONANCIA"); K ("env_amt", 313, 505, 58, "ENVOLVENTE"); K ("lfo_vcf", 413, 505, 58, "LFO", pk ("LFO AL FILTRO", "LFO TO FILTER")); K ("kbd", 513, 505, 58, "TECLADO");
        env (588, 482, pk ("ENVOLVENTE", "ENVELOPE"), "ENV", { "attack", "decay", "sustain", "release" });
        mod (1082, 400, 182, 216, "VCA"); lab (pk ("QUIÉN MANEJA EL VOLUMEN", "WHAT DRIVES THE LEVEL"), 1173, 440, 11); S ("vca_mode", { 1106, 458, 134, 72 });
    }
};

//============================================================================== ILLUMINARY (CS-80)
struct Ribbon2 : Control
{
    using Control::Control; float v = 0, start = 0; std::unique_ptr<ParameterAttachment> pa;
    void init() { pa = std::make_unique<ParameterAttachment> (param, [this] (float x) { v = x; repaint(); }, nullptr); pa->sendInitialUpdate(); setMouseCursor (MouseCursor::LeftRightResizeCursor); }
    void mouseDown (const MouseEvent& e) override { if (e.mods.isPopupMenu()) return; pa->beginGesture(); start = e.position.x; }
    void mouseDrag (const MouseEvent& e) override { if (! e.mods.isPopupMenu()) pa->setValueAsPartOfGesture (jlimit (-1.0f, 1.0f, (e.position.x - start) / ((float) getWidth() * 0.5f))); }
    void mouseUp (const MouseEvent& e) override { if (e.mods.isPopupMenu()) return; pa->setValueAsPartOfGesture (0.0f); pa->endGesture(); }
    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat(); inset (g, r, 5);
        for (int i = 1; i < 24; ++i) { g.setColour (Colours::white.withAlpha (i == 12 ? 0.35f : 0.08f)); g.drawVerticalLine ((int) (r.getWidth() * (float) i / 24), 5, r.getBottom() - 5); }
        const float cx = r.getCentreX() + v * r.getWidth() * 0.48f; g.setColour (accent.withAlpha (0.2f)); g.fillRoundedRectangle (Rectangle<float> (26, r.getHeight() - 6).withCentre ({ cx, r.getCentreY() }), 5);
        g.setColour (accent); g.fillRoundedRectangle (Rectangle<float> (4, r.getHeight() - 10).withCentre ({ cx, r.getCentreY() }), 2);
    }
};
struct IlluminaryPage : Page2
{
    explicit IlluminaryPage (Context& c) : Page2 (c, 4)
    {
        for (int L = 0; L < 2; ++L)
        {
            const String n ("l" + String (L + 1) + "_"), w (L == 0 ? "I " : "II "); const float y = L == 0 ? 136.0f : 300.0f, k = y + 34;
            mod (16, y, 1248, 150, pk ("CANAL ", "CHANNEL ") + w.trim()); S (n + "feet", { 30, y + 34, 62, 84 });
            const char* o[] = { "saw", "pulse", "pw", "noise" }; const char* ol[] = { "SIERRA", "PULSO", "ANCHO", "RUIDO" };
            for (int i = 0; i < 4; ++i) K (n + o[i], 134.0f + (float) i * 72, k, 50, ol[i], w + i18n::tr (ol[i]));
            lines.push_back ({ 392, y + 26, 1, 108 });
            filterScopes.push_back (&G ({ 404, y + 28, 196, 104 }, { n + "hpf", n + "lpf", n + "res" }, [this, n] (Graphics& g, Rectangle<float> b)
            {   // pasaaltos y pasabajos en serie, como los calcula el motor
                Path p; const float rs = raw (n + "res"), fh = raw (n + "hpf"), fl = raw (n + "lpf"); const float mid = b.getY() + b.getHeight() * 0.42f;
                for (int i = 0; i <= 200; ++i)
                {
                    const float f = 20.0f * std::pow (1000.0f, (float) i / 200); const std::complex<float> a (0, f / fh), l (0, f / fl);
                    const float m = std::abs ((a * a / (a * a + (2.0f - 1.96f * rs * 0.6f) * a + 1.0f)) * (1.0f / (l * l + (2.0f - 1.96f * rs) * l + 1.0f)));
                    const float yy = jlimit (b.getY() + 4, b.getBottom() - 2, mid - 20 * std::log10 (jmax (1e-5f, m)) * b.getHeight() / 62), x = b.getX() + 1 + (b.getWidth() - 2) * (float) i / 200;
                    if (i == 0) p.startNewSubPath (x, yy); else p.lineTo (x, yy);
                }
                g.setColour (Colour (0xff2c3a1c)); g.drawHorizontalLine ((int) mid, b.getX() + 1, b.getRight() - 1);
                Path fl2 (p); fl2.lineTo (b.getRight() - 1, b.getBottom() - 1); fl2.lineTo (b.getX() + 1, b.getBottom() - 1); fl2.closeSubPath(); g.setColour (acc.withAlpha (0.12f)); g.fillPath (fl2); glowPath (g, p, acc, 1.8f); scopeCap (g, "HPF + LPF");
            }));
            const char* f[] = { "hpf", "lpf", "res", "fenv" }; const char* fl[] = { "PASAALTOS", "PASABAJOS", "RESON.", "ENV" };
            for (int i = 0; i < 4; ++i) K (n + f[i], 644.0f + (float) i * 76, k, 50, fl[i], w + i18n::tr (fl[i]));
            lines.push_back ({ 916, y + 26, 1, 108 });
            const char* a[] = { "attack", "decay", "sustain", "release" }; const String al[] = { "ATAQUE", u8 ("CAÍDA"), u8 ("SOSTÉN"), u8 ("LIBERACIÓN") };
            for (int i = 0; i < 4; ++i) K (n + a[i], 964.0f + (float) i * 82, k, 50, al[i], w + i18n::tr (al[i]));
        }
        const float y = 464, k = y + 36;
        mod (16, y, 176, 152, pk ("MEZCLA", "MIX")); K ("balance", 62, k, 56, "I / II", "BALANCE I / II", true); K ("detune", 146, k, 56, "DESAF. II", {}, true);
        mod (204, y, 176, 152, pk ("ANILLO", "RING MOD")); K ("ring_depth", 250, k, 56, "PROFUND.", pk ("ANILLO PROF.", "RING DEPTH")); K ("ring_speed", 334, k, 56, "VELOC.", pk ("ANILLO VELOC.", "RING SPEED"));
        mod (392, y, 176, 152, "AFTERTOUCH"); K ("at_bright", 438, k, 56, "BRILLO", "AFTERTOUCH BRILLO"); K ("at_vib", 522, k, 56, "VIBRATO", "AFTERTOUCH VIBRATO");
        mod (580, y, 176, 152, "PORTAMENTO"); K ("porta", 626, k, 56, "TIEMPO", "PORTAMENTO"); P ("gliss", 710, k + 14, "GLISSANDO");
        mod (768, y, 496, 152, pk ("CINTA", "RIBBON")); extras.add (pre + "ribbon"); auto& r = put (std::make_unique<Ribbon2> (ctx, pre + "ribbon"), { 784, 498, 464, 62 }); r.accent = acc; r.init();
        lab (pk ("APOYÁ Y DESLIZÁ PARA DOBLAR EL TONO ±12 ST", "PRESS AND SLIDE TO BEND ±12 ST"), 1016, 582, 11.5f, col::soft); texts.back().r = { 784, 572, 464, 18 };
    }
};

//============================================================================== TRAP PROD (DX7)
struct AlgScope : Component
{
    AlgScope (Context& c, Colour a) : accent (a), att (*c.proc.state.getParameter ("dx7_algorithm"), [this] (float v) { alg = jlimit (1, 32, roundToInt (v)); repaint(); if (onChange) onChange(); }, nullptr), ctx (c)
    { att.sendInitialUpdate(); getProperties().set ("help", "dx7_algorithm"); setMouseCursor (MouseCursor::PointingHandCursor); }
    void go (int d) { ctx.proc.pushHistory(); att.setValueAsCompleteGesture ((float) ((alg - 1 + d + 32) % 32 + 1)); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override { go (w.deltaY > 0 ? -1 : 1); }
    void mouseDown (const MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) return;
        if (e.y < 32) { go (e.x < getWidth() / 2 ? -1 : 1); return; }
        for (int o = 0; o < 6; ++o) if (box[o].expanded (3).contains (e.position) && onSelect) onSelect (o);
    }
    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat(); scopeFrame (g, r); const Colour ink (0xffd6f08a), dimc (0xff5f7a3a);
        g.setColour (Colour (0xff9bb860)); g.fillPath (arrow ({ 14, 11, 10, 11 }, 0)); g.fillPath (arrow ({ r.getRight() - 24, 11, 10, 11 }, 1));
        v2::text (g, i18n::tr ("ALGORITMO") + " " + String (alg).paddedLeft ('0', 2), { 0, 6, r.getWidth(), 22 }, Face::c700, 17, ink);
        const auto& a = dsp::DX7Engine::algorithms()[(size_t) alg - 1];
        int tgt[6], depth[6], per[7] {}, slot[6], mx = 0;
        for (int o = 0; o < 6; ++o) { tgt[o] = -1; for (int k = 0; k < 6; ++k) if ((a.mods[(size_t) k] >> o) & 1) { tgt[o] = k; break; } }
        for (int o = 0; o < 6; ++o) { int d = 0, t = o; while (tgt[t] >= 0 && d < 6) { t = tgt[t]; ++d; } depth[o] = d; mx = jmax (mx, d); slot[o] = per[d]++; }
        const float base = r.getBottom() - 26, area = r.getHeight() - 82;
        for (int o = 0; o < 6; ++o) box[o] = Rectangle<float> (34, 24).withCentre ({ r.getWidth() * (float) (slot[o] + 1) / (float) (per[depth[o]] + 1), base - area * (float) depth[o] / (float) jmax (3, mx) });
        g.setColour (dimc);
        for (int o = 0; o < 6; ++o)
        {
            for (int k = 0; k < 6; ++k) if ((a.mods[(size_t) k] >> o) & 1) g.drawLine ({ { box[o].getCentreX(), box[o].getBottom() }, { box[k].getCentreX(), box[k].getY() } }, 1.6f);
            if ((a.carriers >> o) & 1) g.drawLine (box[o].getCentreX(), box[o].getBottom(), box[o].getCentreX(), r.getBottom() - 6, 1.6f);
            if (o == a.feedbackOp) { Path l; const auto b = box[o]; l.startNewSubPath (b.getRight(), b.getCentreY()); l.lineTo (b.getRight() + 8, b.getCentreY()); l.lineTo (b.getRight() + 8, b.getY() - 7); l.lineTo (b.getCentreX(), b.getY() - 7); l.lineTo (b.getCentreX(), b.getY()); g.strokePath (l, PathStrokeType (1.4f)); }
        }
        g.drawHorizontalLine ((int) r.getBottom() - 6, 20, r.getRight() - 20);
        for (int o = 0; o < 6; ++o)
        {
            const bool car = (a.carriers >> o) & 1, sel = o == selected; g.setColour (car ? accent : Colour (0xff1a240f)); g.fillRoundedRectangle (box[o], 4);
            g.setColour (sel ? col::mustardHi : accent.withAlpha (0.7f)); g.drawRoundedRectangle (box[o], 4, sel ? 2.2f : 1.2f);
            v2::text (g, String (o + 1), box[o], Face::c700, 15, car ? col::ink : ink, Justification::centred, 0);
        }
    }
    std::function<void (int)> onSelect; std::function<void()> onChange; int selected = 0, alg = 5; Colour accent; Rectangle<float> box[6]; ParameterAttachment att; Context& ctx;
};
struct TrapPage : Page2
{
    AlgScope* alg; Bar bars[6]; std::vector<std::unique_ptr<Btn>> ops; std::vector<Component*> sets[6]; int sel = 0;
    explicit TrapPage (Context& c) : Page2 (c, 5)
    {
        mod (16, 136, 340, 250, pk ("ALGORITMO", "ALGORITHM")); extras.add ("dx7_algorithm"); alg = &put (std::make_unique<AlgScope> (ctx, acc), { 30, 160, 312, 214 });
        alg->onSelect = [this] (int o) { select (o); }; alg->onChange = [this] { roles(); };
        mod (368, 136, 572, 250, pk ("OPERADORES", "OPERATORS"));
        for (int o = 0; o < 6; ++o)
        {
            const float x = 420.0f + (float) o * 94; auto b = std::make_unique<Btn> ("", Btn::Look::small); b->px = 13; b->setBounds ((int) x - 41, 160, 82, 32); b->getProperties().set ("help", "ui:dx_op");
            b->onClick = [this, o] { select (o); }; addAndMakeVisible (*b); ops.push_back (std::move (b));
            auto& k = K ("op" + String (o + 1) + "_level", x - 12, 236, 62, "NIVEL", "OP " + String (o + 1) + " " + i18n::tr ("NIVEL")); bars[o].c = acc; bars[o].v = k.value(); bars[o].setBounds ((int) x + 24, 212, 14, 156); addAndMakeVisible (bars[o]);
            k.onChange = [this, o, &k] { bars[o].v = k.value(); bars[o].repaint(); };
        }
        mod (952, 136, 312, 250, u8 ("FEEDBACK · LFO")); K ("feedback", 1030, 164, 56, "FEEDBACK"); K ("lfo_rate", 1186, 164, 56, "LFO VELOC."); K ("lfo_pitch", 1030, 274, 56, "LFO TONO"); K ("lfo_amp", 1186, 274, 56, "LFO VOLUMEN");
        mod (16, 400, 300, 216, {}); mod (328, 400, 150, 216, "VELOCITY"); mod (490, 400, 774, 216, {});
        for (int o = 0; o < 6; ++o)
        {
            const size_t k0 = knobs.size(), s0 = scopes.size(); const String n ("op" + String (o + 1) + "_"), w ("OP " + String (o + 1) + " ");
            K (n + "coarse", 72, 462, 64, "RATIO", w + "RATIO"); K (n + "fine", 166, 466, 58, "FINO", w + i18n::tr ("FINO")); K (n + "detune", 258, 466, 58, "DETUNE", w + "DETUNE", true); K (n + "vel", 403, 466, 58, pk ("RESPUESTA", "RESPONSE"), w + "VELOCITY");
            const StringArray ids { n + "attack", n + "decay", n + "sustain", n + "release" };
            G ({ 504, 424, 350, 180 }, ids, [this, ids] (Graphics& g, Rectangle<float> b) { drawAdsr (g, b, acc, norm (ids[0]), norm (ids[1]), norm (ids[2]), norm (ids[3])); });
            const String l[] = { "ATAQUE", u8 ("CAÍDA"), u8 ("SOSTÉN"), u8 ("LIBERACIÓN") }; for (int i = 0; i < 4; ++i) K (ids[i], 912.0f + (float) i * 96, 462, 64, l[i], w + i18n::tr (l[i]));
            for (size_t i = k0; i < knobs.size(); ++i) sets[o].push_back (knobs[i].get());
            for (size_t i = s0; i < scopes.size(); ++i) sets[o].push_back (scopes[i].get());
        }
        select (0);
    }
    void reveal (const String& id) override { if (id.startsWith ("dx7_op")) { const int o = id.substring (6, 7).getIntValue() - 1; if (o >= 0 && o < 6 && o != sel && ! id.endsWith ("_level")) select (o); } }
    bool carrier (int o) const { return (dsp::DX7Engine::algorithms()[(size_t) alg->alg - 1].carriers >> o) & 1; }
    void roles() { for (int o = 0; o < (int) ops.size(); ++o) ops[(size_t) o]->setButtonText ("OP " + String (o + 1) + u8 (" · ") + (carrier (o) ? pk ("SUENA", "SOUND") : pk ("MOD", "MOD"))); if (onStatic && ! ops.empty()) onStatic(); }
    void select (int o)
    {
        sel = o; alg->selected = o; alg->repaint(); for (int i = 0; i < 6; ++i) { ops[(size_t) i]->setToggleState (i == o, dontSendNotification); for (auto* c : sets[i]) c->setVisible (i == o); }
        roles();
    }
    void drawStatic (Graphics& g) override
    {
        const String w ("OP " + String (sel + 1)); mods[3].t = w + pk (" · FRECUENCIA", " · FREQUENCY"); mods[5].t = w + (carrier (sel) ? pk (" · ENVOLVENTE DE VOLUMEN", " · VOLUME ENVELOPE") : pk (" · ENVOLVENTE DEL BRILLO", " · BRIGHTNESS ENVELOPE"));
        Page2::drawStatic (g);
    }
};

//============================================================================== ARTURITO (M1)
struct ArturitoPage : Page2
{
    explicit ArturitoPage (Context& c) : Page2 (c, 6)
    {
        for (int s = 1; s <= 2; ++s)
        {
            const String n ("s" + String (s) + "_"), w (pk ("FUENTE ", "SOURCE ") + String (s) + " "); const float x = s == 1 ? 16.0f : 408.0f; mod (x, 136, 380, 250, w.trim() + u8 (" · PCM"));
            extras.add (pre + n + "wave"); extras.add (pre + n + "extra"); put (std::make_unique<Samples2> (ctx, pre + n), { x + 14, 162, 352, 34 });
            G ({ x + 14, 204, 352, 62 }, { n + "wave", n + "extra" }, [this, n] (Graphics& g, Rectangle<float> b)
            {   // la muestra de verdad: picos de sus datos
                const auto& ms = dsp::M1Engine::multisamples()[raw (n + "extra") > 0.5f ? (size_t) (dsp::M1Engine::numOriginal - 1 + (int) raw (n + "extra")) : (size_t) raw (n + "wave")].data; const int W = (int) b.getWidth() - 4; float top = 0.001f; for (auto q : ms) top = jmax (top, std::abs (q));
                g.setColour (acc); for (int i = 0; i < W; i += 2) { float m = 0; for (size_t k = ms.size() * (size_t) i / (size_t) W; k < jmin (ms.size(), ms.size() * (size_t) (i + 2) / (size_t) W); ++k) m = jmax (m, std::abs (ms[k])); const float h = jmax (1.0f, m / top * (b.getHeight() - 14)); g.fillRect (b.getX() + 2 + (float) i, b.getCentreY() - h * 0.5f, 1.4f, h); }
            });
            K (n + "level", x + 74, 276, 56, "NIVEL", w + i18n::tr ("NIVEL")); K (n + "coarse", x + 190, 276, 56, "SEMITONOS", w + i18n::tr ("SEMITONOS"), true); K (n + "fine", x + 306, 276, 56, "FINO", w + i18n::tr ("FINO"), true);
        }
        mod (800, 136, 270, 250, pk ("EFECTOS", "EFFECTS")); S ("fx_type", { 816, 166, 238, 100 }); K ("fx_mix", 876, 278, 54, pk ("MEZCLA", "MIX"), pk ("EFECTO MEZCLA", "EFFECT MIX")); K ("delay_time", 994, 278, 54, "DELAY");
        mod (1082, 136, 182, 250, "LFO"); K ("lfo_rate", 1173, 164, 56, "VELOC.", "LFO VELOC."); K ("lfo_pitch", 1130, 276, 50, "TONO", pk ("LFO A TONO", "LFO TO PITCH")); K ("lfo_filter", 1216, 276, 50, "FILTRO", pk ("LFO A FILTRO", "LFO TO FILTER"));
        mod (16, 400, 380, 216, pk ("FILTRO DIGITAL · 12 DB", "DIGITAL FILTER · 12 DB")); filterScope ({ 31, 423, 352, 64 }, "cutoff", {}, [] { return FilterType::lp2; }, 0.3f); K ("cutoff", 96, 497, 80, "CORTE"); K ("fenv", 210, 505, 58, "ENVOLVENTE"); K ("vel_filter", 316, 505, 58, "VELOCITY", pk ("VELOCITY AL FILTRO", "VELOCITY TO FILTER"));
        env (408, 422, pk ("ENVOLVENTE DEL FILTRO", "FILTER ENVELOPE"), pk ("FILTRO", "FILTER"), { "f_attack", "f_decay", "f_sustain", "f_release" }); env (842, 422, pk ("ENVOLVENTE DE VOLUMEN", "AMP ENVELOPE"), pk ("VOLUMEN", "AMP"), { "a_attack", "a_decay", "a_sustain", "a_release" });
    }
};

//============================================================================== CALAVERA (ARP 2600)
struct PatchBay2 : Component, help::Provider
{
    PatchBay2 (Context& c, Colour a) : ctx (c), accent (a)
    {
        StringArray ids; for (int i = 1; i <= 4; ++i) for (auto* s : { "_src", "_dst", "_amt" }) ids.add ("arp2600_c" + String (i) + s);
        watch = std::make_unique<Watch> (c, ids, [this] { repaint(); });
    }
    float val (int c, const char* s) const { return ctx.proc.state.getRawParameterValue ("arp2600_c" + String (c + 1) + s)->load(); }
    void set (int c, const char* s, float real) { auto* p = ctx.proc.state.getParameter ("arp2600_c" + String (c + 1) + s); p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (real)); p->endChangeGesture(); }
    static Point<float> jack (bool src, int i) { return { src ? 100.0f : 262.0f, 20.0f + (float) i * 42 }; }
    int hit (bool src, Point<float> p) const { for (int i = 0; i < 6; ++i) if (jack (src, i).getDistanceFrom (p) < 20) return i; return -1; }
    static Colour cable (int c) { static const uint32 k[] = { 0xffd8402e, 0xffe8c23a, 0xff3f8fe0, 0xff46b058 }; return Colour (k[c]); }
    String helpKeyAt (Point<int> p) override { const int r = (int) ((float) (p.y - 262) / 82) * 2 + (p.x > getWidth() / 2 ? 1 : 0); return p.y > 262 && r < 4 ? "arp2600_c" + String (r + 1) + "_src" : "arp2600_c1_src"; }
    void mouseDown (const MouseEvent& e) override { from = e.mods.isPopupMenu() ? -1 : hit (true, e.position); at = e.position; for (int c = 0; c < 4; ++c) if (xBox (c).contains (e.position) && plugged (c)) { ctx.proc.pushHistory(); set (c, "_amt", 0); } }
    void mouseDrag (const MouseEvent& e) override { if (from >= 0) { at = e.position; repaint(); } }
    void mouseUp (const MouseEvent& e) override
    {
        const int d = from >= 0 ? hit (false, e.position) : -1; if (d >= 0) connect (from, d); from = -1; repaint();
    }
    void connect (int s, int d)
    {
        for (int c = 0; c < 4; ++c) if (plugged (c) && (int) val (c, "_src") == s && (int) val (c, "_dst") == d) return;
        for (int c = 0; c < 4; ++c) if (! plugged (c)) { ctx.proc.pushHistory(); set (c, "_src", (float) s); set (c, "_dst", (float) d); set (c, "_amt", 0.4f); return; }
    }
    bool plugged (int c) const { return std::abs (val (c, "_amt")) > 0.005f; }
    Rectangle<float> xBox (int c) const { return { (c % 2 ? 338.0f : 160.0f), 266.0f + (float) (c / 2) * 82, 18, 18 }; }
    void paint (Graphics& g) override
    {
        for (int s = 0; s < 2; ++s)
            for (int i = 0; i < 6; ++i)
            {
                const auto p = jack (s == 0, i); const auto& n = s == 0 ? dsp::Arp2600Engine::cableSources() : dsp::Arp2600Engine::cableDestinations();
                g.setGradientFill (ColourGradient (Colour (0xffe0dbd0), p.x - 7, p.y - 7, Colour (0xff5b564c), p.x + 8, p.y + 8, false)); g.fillEllipse (Rectangle<float> (24, 24).withCentre (p)); g.setColour (Colour (0xff0a0806)); g.fillEllipse (Rectangle<float> (14, 14).withCentre (p));
                v2::text (g, i18n::tr (n[i]), s == 0 ? Rectangle<float> (0, p.y - 9, 82, 18) : Rectangle<float> (280, p.y - 9, 80, 18), Face::c700, 12.5f, col::cream, s == 0 ? Justification::centredRight : Justification::centredLeft, 0.04f);
            }
        auto draw = [&g] (Point<float> a, Point<float> b, Colour c, float w, float sag)
        { Path p; p.startNewSubPath (a); p.cubicTo (a.translated (45, sag), b.translated (-45, sag), b); g.setColour (Colours::black.withAlpha (0.5f)); g.strokePath (p, PathStrokeType (w + 3, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation (1.5f, 3)); g.setColour (c); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); for (auto q : { a, b }) { g.setColour (c.darker (0.35f)); g.fillEllipse (Rectangle<float> (15, 15).withCentre (q)); g.setColour (c.brighter (0.4f)); g.fillEllipse (Rectangle<float> (6, 6).withCentre (q)); } };
        for (int c = 0; c < 4; ++c) if (plugged (c)) draw (jack (true, (int) val (c, "_src")), jack (false, (int) val (c, "_dst")), cable (c), 3.0f + 3.0f * std::abs (val (c, "_amt")), 26.0f + (float) c * 9);
        if (from >= 0) draw (jack (true, from), at, accent, 4, 30);
        for (int c = 0; c < 4; ++c)
        {
            const float x = c % 2 ? 180.0f : 2.0f, y = 262.0f + (float) (c / 2) * 82; const bool on = plugged (c); inset (g, { x, y, 176, 76 });
            g.setColour (cable (c).withAlpha (on ? 1.0f : 0.35f)); g.fillRoundedRectangle (x + 72, y + 12, 26, 5, 2.5f);
            v2::text (g, "CABLE " + String (c + 1), { x + 72, y + 18, 90, 18 }, Face::c700, 12, on ? col::cream2 : col::faint, Justification::centredLeft, 0.04f);
            if (! on) { v2::text (g, pk ("LIBRE", "FREE"), { x + 72, y + 40, 90, 18 }, Face::c700, 13, col::faint, Justification::centredLeft, 0.04f); continue; }
            g.setFont (font (Face::c700, 13, 0.02f)); g.setColour (col::mustardHi); g.drawFittedText (i18n::tr (dsp::Arp2600Engine::cableSources()[(int) val (c, "_src")]), Rectangle<float> (x + 72, y + 34, 98, 17).toNearestInt(), Justification::centredLeft, 1, 0.7f);
            g.fillPath (arrow ({ x + 73, y + 55, 6, 8 }, 1)); g.drawFittedText (i18n::tr (dsp::Arp2600Engine::cableDestinations()[(int) val (c, "_dst")]), Rectangle<float> (x + 84, y + 50, 88, 17).toNearestInt(), Justification::centredLeft, 1, 0.7f);
            const auto q = xBox (c).getCentre(); g.setColour (col::dim); g.drawLine (q.x - 4, q.y - 4, q.x + 4, q.y + 4, 1.7f); g.drawLine (q.x + 4, q.y - 4, q.x - 4, q.y + 4, 1.7f);
        }
    }
    Context& ctx; Colour accent; std::unique_ptr<Watch> watch; int from = -1; Point<float> at;
};
struct CalaveraPage : Page2
{
    explicit CalaveraPage (Context& c) : Page2 (c, 7)
    {
        mod (16, 136, 122, 250, "VCO 1"); S ("vco1_wave", { 30, 166, 94, 52 }); K ("vco1_level", 77, 262, 58, "NIVEL", "VCO 1 NIVEL");
        mod (150, 136, 282, 250, "VCO 2"); S ("vco2_wave", { 164, 166, 104, 130 }); K ("vco2_tune", 316, 164, 54, u8 ("AFINACIÓN"), u8 ("VCO 2 AFINACIÓN"), true); K ("vco2_pw", 390, 164, 54, "ANCHO", "VCO 2 ANCHO"); K ("vco2_level", 353, 274, 58, "NIVEL", "VCO 2 NIVEL");
        G ({ 164, 306, 104, 66 }, { "vco2_wave", "vco2_pw" }, [this] (Graphics& g, Rectangle<float> b) { const int k = (int) raw ("vco2_wave"); const float pw = raw ("vco2_pw"); drawWave (g, b, acc, [=] (float p) { return k == 0 ? waveAt (2, p) : (k == 1 ? waveAt (3, p) : (k == 2 ? waveAt (0, p) : (k == 3 ? waveAt (6, p) : pulse (p, pw)))); }); });
        mod (444, 136, 252, 250, "VCO 3"); S ("vco3_wave", { 458, 166, 92, 52 }); K ("vco3_tune", 594, 164, 54, u8 ("AFINACIÓN"), u8 ("VCO 3 AFINACIÓN"), true); K ("vco3_level", 660, 164, 50, "NIVEL", "VCO 3 NIVEL"); P ("vco3_lf", 504, 290, pk ("MODO LFO", "LFO MODE")); K ("vco3_lfrate", 627, 274, 58, "VELOC. LFO", "VCO 3 VELOC.");
        mod (708, 136, 164, 250, pk ("RUIDO · ANILLO", "NOISE · RING")); K ("noise", 750, 164, 54, "RUIDO"); K ("ring", 830, 164, 54, "ANILLO"); lab (pk ("COLOR DEL RUIDO", "NOISE COLOR"), 790, 290); S ("noise_color", { 726, 302, 128, 56 });
        mod (16, 400, 410, 216, pk ("FILTRO", "FILTER")); filterScope ({ 31, 423, 262, 64 }, "cutoff", "res", [this] { const int m = (int) raw ("filter_mode"); return m == 0 ? FilterType::ladder : (m == 1 ? FilterType::bp2 : FilterType::hp2); }, 0, { "filter_mode" }); S ("filter_mode", { 303, 422, 111, 68 });
        K ("cutoff", 72, 497, 80, "CORTE"); K ("res", 174, 505, 58, "RESONANCIA"); K ("fenv", 272, 505, 58, "ADSR", pk ("ADSR AL FILTRO", "ADSR TO FILTER")); K ("kbd", 366, 505, 58, "TECLADO");
        env (438, 272, "ADSR", "ADSR", { "attack", "decay", "sustain", "release" });
        mod (722, 400, 150, 216, u8 ("AR · S&H · GLIDE")); K ("ar_attack", 762, 426, 44, "AR ATAQUE"); K ("ar_release", 834, 426, 44, "AR LIBERAC."); K ("sh_rate", 762, 520, 44, pk ("S&H RELOJ", "S&H CLOCK")); K ("porta", 834, 520, 44, "GLIDE");
        mod (884, 136, 380, 480, pk ("PATCH BAY · 4 CABLES", "PATCH BAY · 4 CABLES"));
        texts.push_back ({ pk ("ARRASTRÁ DE UNA FUENTE A UN DESTINO", "DRAG FROM A SOURCE TO A TARGET"), { 900, 158, 348, 16 }, 11.5f, col::soft, Justification::centred });
        for (int i = 1; i <= 4; ++i) { extras.add (pre + "c" + String (i) + "_src"); extras.add (pre + "c" + String (i) + "_dst"); }
        put (std::make_unique<PatchBay2> (ctx, acc), { 895, 178, 360, 430 });
        for (int i = 0; i < 4; ++i)
        {
            KnobStyle st; st.size = 42; st.showLabel = false; st.shortName = "CABLE " + String (i + 1); st.accent = PatchBay2::cable (i); st.bipolar = true; st.valuePx = 12;
            knob ((pre + "c" + String (i + 1) + "_amt").toRawUTF8(), (i % 2 ? 1075.0f : 897.0f) + 36, 178 + 262.0f + (float) (i / 2) * 82 + 9, st);
        }
    }
};

//============================================================================== EL QUE LA MATA (VCS3)
struct PinMatrix2 : Component, help::Provider
{
    explicit PinMatrix2 (Context& c) : ctx (c)
    { for (int r = 0; r < 8; ++r) for (int k = 0; k < 7; ++k) { a.push_back (std::make_unique<ParameterAttachment> (*c.proc.state.getParameter (dsp::VCS3Engine::pinId (r, k)), [this, r, k] (float v) { on[r][k] = v > 0.5f; repaint(); }, nullptr)); a.back()->sendInitialUpdate(); } setMouseCursor (MouseCursor::PointingHandCursor); }
    Rectangle<float> cell (int r, int c) const { return { 84.0f + (float) c * 38, 62.0f + (float) r * 34, 38, 34 }; }
    String helpKeyAt (Point<int> p) override { for (int r = 0; r < 8; ++r) for (int c = 0; c < 7; ++c) if (cell (r, c).contains (p.toFloat())) return "pin:" + String (r) + ":" + String (c); return {}; }
    void mouseDown (const MouseEvent& e) override { if (! e.mods.isPopupMenu()) for (int r = 0; r < 8; ++r) for (int c = 0; c < 7; ++c) if (cell (r, c).contains (e.position)) { ctx.proc.pushHistory(); a[(size_t) (r * 7 + c)]->setValueAsCompleteGesture (on[r][c] ? 0.0f : 1.0f); return; } }
    void paint (Graphics& g) override
    {
        Rectangle<float> pl (84, 62, 266, 272); g.setGradientFill (ColourGradient::vertical (Colour (0xffe6decb), pl.getY(), Colour (0xffc9bfa8), pl.getBottom())); g.fillRoundedRectangle (pl, 4);
        for (int c = 0; c < 7; ++c) { const auto r = cell (0, c); Graphics::ScopedSaveState s (g); g.addTransform (AffineTransform::rotation (degreesToRadians (-55.0f), r.getCentreX(), 56)); v2::text (g, i18n::tr (dsp::VCS3Engine::pinDestinations()[c]), { r.getCentreX() + 2, 47, 80, 18 }, Face::c700, 12.5f, col::cream, Justification::centredLeft, 0.04f); }
        for (int r = 0; r < 8; ++r)
        {
            v2::text (g, i18n::tr (dsp::VCS3Engine::pinSources()[r]), { 0, cell (r, 0).getY(), 78, 34 }, Face::c700, 12, col::cream, Justification::centredRight, 0.02f);
            for (int c = 0; c < 7; ++c)
            {
                const auto ce = cell (r, c); const auto p = ce.getCentre(); g.setColour (Colours::black.withAlpha (0.13f)); g.drawRect (ce, 0.7f); g.setColour (Colour (0xff2a2622)); g.fillEllipse (Rectangle<float> (9, 9).withCentre (p));
                if (! on[r][c]) continue;
                g.setColour (Colours::black.withAlpha (0.35f)); g.fillEllipse (Rectangle<float> (22, 22).withCentre (p.translated (1.5f, 3))); g.setGradientFill (ColourGradient (Colour (0xffd7a6ff), p.x - 6, p.y - 6, Colour (0xff6a2fb0), p.x + 8, p.y + 8, false)); g.fillEllipse (Rectangle<float> (21, 21).withCentre (p)); g.setColour (Colours::white.withAlpha (0.7f)); g.fillEllipse (Rectangle<float> (6, 6).withCentre (p.translated (-4, -4)));
            }
        }
    }
    Context& ctx; bool on[8][7] {}; std::vector<std::unique_ptr<ParameterAttachment>> a;
};
struct Joy2 : Component
{
    Joy2 (Context& c, Colour a) : accent (a), ctx (c), ax (*c.proc.state.getParameter ("vcs3_joy_x"), [this] (float v) { x = v; repaint(); }, nullptr), ay (*c.proc.state.getParameter ("vcs3_joy_y"), [this] (float v) { y = v; repaint(); }, nullptr)
    { ax.sendInitialUpdate(); ay.sendInitialUpdate(); getProperties().set ("help", "ui:joystick"); setMouseCursor (MouseCursor::CrosshairCursor); }
    void mouseDown (const MouseEvent& e) override { if (e.mods.isPopupMenu()) return; ctx.proc.pushHistory(); ax.beginGesture(); ay.beginGesture(); mouseDrag (e); }
    void mouseDrag (const MouseEvent& e) override { if (e.mods.isPopupMenu()) return; const auto p = getLocalBounds().toFloat(); ax.setValueAsPartOfGesture (jlimit (-1.0f, 1.0f, (e.position.x - p.getCentreX()) / (p.getWidth() * 0.42f))); ay.setValueAsPartOfGesture (jlimit (-1.0f, 1.0f, (p.getCentreY() - e.position.y) / (p.getHeight() * 0.42f))); }
    void mouseUp (const MouseEvent& e) override { if (e.mods.isPopupMenu()) return; ax.endGesture(); ay.endGesture(); }
    void paint (Graphics& g) override
    {
        auto p = getLocalBounds().toFloat(); inset (g, p, 8); g.setColour (Colours::white.withAlpha (0.1f)); g.drawVerticalLine ((int) p.getCentreX(), 6, p.getBottom() - 6); g.drawHorizontalLine ((int) p.getCentreY(), 6, p.getRight() - 6);
        const Point<float> k (p.getCentreX() + x * p.getWidth() * 0.42f, p.getCentreY() - y * p.getHeight() * 0.42f); g.setColour (Colour (0xffb9b4aa)); g.drawLine ({ p.getCentre(), k }, 4);
        g.setGradientFill (ColourGradient (accent.brighter (0.5f), k.x - 8, k.y - 8, accent.darker (0.7f), k.x + 10, k.y + 10, false)); g.fillEllipse (Rectangle<float> (28, 28).withCentre (k));
    }
    Colour accent; Context& ctx; float x = 0, y = 0; ParameterAttachment ax, ay;
};
struct MataPage : Page2
{
    PinMatrix2* pins = nullptr;
    Rectangle<int> controlRect (const String& id) override
    { for (int r = 0; r < 8; ++r) for (int k = 0; k < 7; ++k) if (id == dsp::VCS3Engine::pinId (r, k)) return (pins->cell (r, k) + pins->getPosition().toFloat()).toNearestInt(); return Page2::controlRect (id); }
    explicit MataPage (Context& c) : Page2 (c, 8)
    {
        auto four = [this] (float x, float w, const String& t, const String& o, std::array<const char*, 4> ids, std::array<String, 4> l) { mod (x, 136, w, 250, t); for (int i = 0; i < 4; ++i) K (o + ids[(size_t) i], x + w * (i % 2 ? 0.74f : 0.27f), 164.0f + (float) (i / 2) * 110, 54, l[(size_t) i], t + " " + i18n::tr (l[(size_t) i]), i == 0); };
        four (16, 164, "OSC 1", "osc1_", { "tune", "shape", "sine", "saw" }, { u8 ("AFINACIÓN"), "FORMA", "SENO", "SIERRA" });
        four (192, 164, "OSC 2", "osc2_", { "tune", "pw", "square", "tri" }, { u8 ("AFINACIÓN"), "ANCHO", "CUADRADA", u8 ("TRIÁNGULO") });
        mod (368, 136, 226, 250, "OSC 3"); P ("osc3_lf", 408, 178, pk ("MODO LFO", "LFO MODE")); K ("osc3_rate", 480, 164, 54, "VELOC.", "OSC 3 VELOC."); K ("osc3_tune", 552, 164, 54, u8 ("AFINACIÓN"), u8 ("OSC 3 AFINACIÓN"), true); K ("osc3_square", 430, 274, 54, "CUADRADA", "OSC 3 CUADRADA"); K ("osc3_tri", 530, 274, 54, u8 ("TRIÁNGULO"), u8 ("OSC 3 TRIÁNGULO"));
        mod (606, 136, 264, 250, pk ("RUIDO · ANILLO · RESORTE", "NOISE · RING · SPRING")); K ("noise", 680, 164, 54, "RUIDO"); K ("noise_color", 796, 164, 54, "COLOR", pk ("COLOR DEL RUIDO", "NOISE COLOR")); K ("ring", 680, 274, 54, "ANILLO"); K ("reverb", 796, 274, 54, pk ("RESORTE", "SPRING"));
        mod (16, 400, 208, 216, pk ("FILTRO", "FILTER")); filterScope ({ 29, 423, 184, 64 }, "cutoff", "res", ladderType); K ("cutoff", 74, 497, 76, "CORTE"); K ("res", 168, 505, 58, "RESPUESTA");
        mod (236, 400, 366, 216, pk ("TRAPEZOIDE", "TRAPEZOID"));
        G ({ 250, 423, 214, 64 }, { "env_attack", "env_on", "env_decay", "env_off", "env_trig" }, [this] (Graphics& g, Rectangle<float> b)
        {
            const char* n[] = { "env_attack", "env_on", "env_decay", "env_off" }; float w[4], t = 0; for (int i = 0; i < 4; ++i) t += w[i] = 0.1f + norm (n[i]); const bool rep = raw ("env_trig") > .5f; const float k = (b.getWidth() - 14) / (t * (rep ? 2.0f : 1.0f)), y0 = b.getBottom() - 8, y1 = b.getY() + 20; float x = b.getX() + 7;
            Path p; p.startNewSubPath (x, y0); for (int q = 0; q < (rep ? 2 : 1); ++q) { p.lineTo (x += w[0] * k, y1); p.lineTo (x += w[1] * k, y1); p.lineTo (x += w[2] * k, y0); p.lineTo (x += w[3] * k, y0); }
            glowPath (g, p, acc, 1.8f); scopeCap (g, rep ? pk ("SE REPITE SOLO", "SELF REPEATING") : pk ("UNA VEZ POR TECLA", "ONCE PER KEY"));
        });
        S ("env_trig", { 476, 426, 112, 58 }); const char* t[] = { "env_attack", "env_on", "env_decay", "env_off" }; const String tl[] = { "ATAQUE", "ENCENDIDO", u8 ("CAÍDA"), "APAGADO" }; for (int i = 0; i < 4; ++i) K (t[i], 286.0f + (float) i * 88, 503, 54, tl[i], pk ("TRAP. ", "TRAP. ") + i18n::tr (tl[i]));
        mod (614, 400, 256, 216, pk ("CANTIDADES", "AMOUNTS")); lab (pk ("TRAPEZOIDE A", "TRAPEZOID TO"), 742, 428, 11); K ("env_vca", 690, 438, 46, "VCA", "TRAP. A VCA"); K ("env_filter", 794, 438, 46, "FILTRO", pk ("TRAP. A FILTRO", "TRAP. TO FILTER"));
        lab (pk ("MATRIZ A", "MATRIX TO"), 742, 520, 11); K ("depth_pitch", 662, 530, 42, "TONO", pk ("MATRIZ A TONO", "MATRIX TO PITCH")); K ("depth_filter", 742, 530, 42, "CORTE", pk ("MATRIZ A CORTE", "MATRIX TO CUTOFF")); K ("depth_vca", 822, 530, 42, "VCA", pk ("MATRIZ A VCA", "MATRIX TO VCA"));
        mod (882, 136, 382, 480, pk ("MATRIZ DE PINES", "PIN MATRIX")); for (int r = 0; r < 8; ++r) for (int k = 0; k < 7; ++k) extras.add (dsp::VCS3Engine::pinId (r, k)); extras.add ("vcs3_joy_x"); extras.add ("vcs3_joy_y");
        pins = &put (std::make_unique<PinMatrix2> (ctx), { 896, 150, 356, 338 });
        put (std::make_unique<Joy2> (ctx, acc), { 1061, 496, 106, 106 });
        texts.push_back ({ "JOYSTICK", { 940, 520, 108, 20 }, 14, col::cream, Justification::centredRight }); texts.push_back ({ pk ("CONECTALO CON LOS PINES", "PATCH IT WITH THE PINS"), { 890, 542, 158, 16 }, 11, col::soft, Justification::centredRight });
    }
};

std::unique_ptr<EnginePage2> createEnginePage2 (int e, Context& c)
{
    switch (e)
    {
        case 1: return std::make_unique<ProfetaPage> (c);
        case 2: return std::make_unique<PiterPage> (c);
        case 3: return std::make_unique<JunaPage> (c);
        case 4: return std::make_unique<IlluminaryPage> (c);
        case 5: return std::make_unique<TrapPage> (c);
        case 6: return std::make_unique<ArturitoPage> (c);
        case 7: return std::make_unique<CalaveraPage> (c);
        default: return std::make_unique<MataPage> (c);
    }
}
}
