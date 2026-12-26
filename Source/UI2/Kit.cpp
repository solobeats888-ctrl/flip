#include "Kit.h"
#include <BinaryData.h>
#include <complex>
#include "../UI/Theme.h"
#include "../Help/I18n.h"
#include "../Help/Help.h"

namespace flipper::v2
{
using namespace juce;
static constexpr float A0 = -135.0f, A1 = 135.0f;
static float ang (float v) { return degreesToRadians (A0 + (A1 - A0) * v); }

//============================================================================== letra
Font font (Face f, float px, float tracking)
{
    struct Faces
    {
        Typeface::Ptr t[5];
        Faces()
        {
            auto load = [] (const char* d, int n) { return Typeface::createSystemTypefaceFor (d, (size_t) n); };
            t[0] = load (FlipperBinary::BebasNeueRegular_ttf, FlipperBinary::BebasNeueRegular_ttfSize);
            t[1] = load (FlipperBinary::BarlowCondensedSemiBold_ttf, FlipperBinary::BarlowCondensedSemiBold_ttfSize);
            t[2] = load (FlipperBinary::BarlowCondensedBold_ttf, FlipperBinary::BarlowCondensedBold_ttfSize);
            t[3] = load (FlipperBinary::BarlowSemiCondensedMedium_ttf, FlipperBinary::BarlowSemiCondensedMedium_ttfSize);
            t[4] = load (FlipperBinary::BarlowSemiCondensedSemiBold_ttf, FlipperBinary::BarlowSemiCondensedSemiBold_ttfSize);
        }
    };
    static Faces faces;
    return Font (FontOptions (faces.t[(int) f]).withPointHeight (px)).withExtraKerningFactor (tracking);
}

void text (Graphics& g, const String& s, Rectangle<float> r, Face f, float px, Colour c, Justification j, float tr)
{
    g.setColour (c);
    g.setFont (font (f, px, tr));
    g.drawText (s, r, j, false);
}

float textW (const String& s, Face f, float px, float tr) { return GlyphArrangement::getStringWidth (font (f, px, tr), s); }

//============================================================================== piezas
Colour accentOf (int e)
{
    static const uint32 c[] = { 0xff8fae3a, 0xffe9c45a, 0xffff8a2a, 0xffff4fa0, 0xffb7e86a, 0xff6cc04a, 0xffff8a20, 0xffeadfc4, 0xffb26bff };
    return Colour (c[jlimit (0, 8, e)]);
}

static void screw (Graphics& g, float x, float y)
{
    Rectangle<float> r (x, y, 7, 7);
    g.setColour (Colours::black.withAlpha (0.8f)); g.fillEllipse (r.translated (0, 1));
    ColourGradient gr (Colour (0xffe2d6bd), x + 2.4f, y + 2.4f, Colour (0xff2a231a), x + 7.5f, y + 7.5f, true);
    gr.addColour (0.6, Colour (0xff6c5f4b));
    g.setGradientFill (gr); g.fillEllipse (r);
    g.setColour (Colour (0xff2a2118));
    g.drawLine (Line<float> (r.getCentre().translated (-2.3f, -1.6f), r.getCentre().translated (2.3f, 1.6f)), 1.0f);
}

void module (Graphics& g, Rectangle<float> r, const String& title)
{
    DropShadow (Colours::black.withAlpha (0.6f), 12, { 0, 6 }).drawForRectangle (g, r.toNearestInt());
    g.setColour (Colour (0xff3d2b18)); g.fillRoundedRectangle (r.expanded (3), 11.0f);
    g.setColour (Colour (0xff090604)); g.fillRoundedRectangle (r.expanded (2), 10.0f);
    g.setGradientFill (ColourGradient::vertical (Colour (0xff1f150d), r.getY(), Colour (0xff130d08), r.getBottom()));
    g.fillRoundedRectangle (r, 8.0f);
    g.setGradientFill (ColourGradient::vertical (Colours::transparentBlack, r.getBottom() - 12, Colours::black.withAlpha (0.4f), r.getBottom()));
    g.fillRoundedRectangle (r.withTop (r.getBottom() - 16), 8.0f);
    g.setColour (Colour (0xff3b2a18)); g.drawRoundedRectangle (r.reduced (0.5f), 7.5f, 1.0f);
    g.setColour (Colour (0x12ffdca0)); g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + 8, r.getRight() - 8);
    screw (g, r.getX() + 6, r.getY() + 6); screw (g, r.getRight() - 13, r.getY() + 6);
    screw (g, r.getX() + 6, r.getBottom() - 13); screw (g, r.getRight() - 13, r.getBottom() - 13);
    if (title.isEmpty()) return;

    const float w = textW (title, Face::bebas, 16, 0.06f) + 20.0f;
    Rectangle<float> p (r.getX() + 15, r.getY() - 8, w, 19);
    g.setColour (Colours::black); g.fillRoundedRectangle (p.translated (0, 2), 3.0f);
    g.setGradientFill (ColourGradient::vertical (Colour (0xffffd96e), p.getY(), Colour (0xffe6a523), p.getBottom()));
    g.fillRoundedRectangle (p, 3.0f);
    g.setColour (Colours::white.withAlpha (0.45f)); g.drawHorizontalLine ((int) p.getY(), p.getX() + 2, p.getRight() - 2);
    g.setColour (Colour (0x66783c00)); g.drawHorizontalLine ((int) p.getBottom() - 1, p.getX() + 2, p.getRight() - 2);
    v2::text (g, title, p.translated (0.5f, 1.0f), Face::bebas, 16, col::ink, Justification::centred, 0.06f);
}

void inset (Graphics& g, Rectangle<float> r, float rad)
{
    g.setColour (Colour (0xff0d0906)); g.fillRoundedRectangle (r, rad);
    g.setGradientFill (ColourGradient::vertical (Colours::black.withAlpha (0.7f), r.getY(), Colours::transparentBlack, r.getY() + 5));
    g.fillRoundedRectangle (r, rad);
    g.setColour (Colour (0xff2c2014)); g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
}

void scopeFrame (Graphics& g, Rectangle<float> r)
{
    g.setGradientFill (ColourGradient::vertical (Colour (0xff0b0f08), r.getY(), Colour (0xff111709), r.getBottom()));
    g.fillRoundedRectangle (r, 6.0f);
    g.setGradientFill (ColourGradient::vertical (Colours::black.withAlpha (0.8f), r.getY(), Colours::transparentBlack, r.getY() + 8));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (Colour (0xff2c3520)); g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
}

void glowPath (Graphics& g, const Path& p, Colour c, float w)
{
    const PathStrokeType::JointStyle j = PathStrokeType::curved;
    g.setColour (c.withAlpha (0.10f)); g.strokePath (p, PathStrokeType (w + 5.0f, j));
    g.setColour (c.withAlpha (0.18f)); g.strokePath (p, PathStrokeType (w + 2.4f, j));
    g.setColour (c); g.strokePath (p, PathStrokeType (w, j));
}

void screenBackground (Graphics& g)
{
    g.setGradientFill (ColourGradient (Colour (0xff1e130c), 640, 240, Colour (0xff0e0906), 640, 1000, true));
    g.fillRect (0, 0, 1280, 800);
    static const Image noise = [] {
        Image n (Image::ARGB, 160, 160, true); Random r (7);
        for (int y = 0; y < 160; ++y) for (int x = 0; x < 160; ++x) n.setPixelAt (x, y, Colour (0xffe6b380).withAlpha (r.nextFloat() * 0.055f));
        return n; }();
    g.setTiledImageFill (noise, 0, 0, 1.0f); g.fillRect (0, 0, 1280, 800);

    // rieles: el costado del pinball
    auto rail = theme::image ("main_playfield_jpg").getClippedImage ({ 0, 330, 26, 960 });
    for (int side = 0; side < 2; ++side)
        for (float y = 0; y < 800; y += 960 * 8 / 26.0f)
        {
            Graphics::ScopedSaveState s (g);
            if (side == 1) g.addTransform (AffineTransform::scale (-1, 1).translated (1280, 0));
            g.setOpacity (0.9f);
            g.drawImageTransformed (rail, AffineTransform::scale (8 / 26.0f).translated (0, y));
        }
}

Path arrow (Rectangle<float> r, int dir)
{
    Path p;
    if (dir == 0) p.addTriangle (r.getRight(), r.getY(), r.getRight(), r.getBottom(), r.getX(), r.getCentreY());
    else if (dir == 1) p.addTriangle (r.getX(), r.getY(), r.getX(), r.getBottom(), r.getRight(), r.getCentreY());
    else p.addTriangle (r.getX(), r.getY(), r.getRight(), r.getY(), r.getCentreX(), r.getBottom());
    return p;
}
Path star (Point<float> c, float r) { Path p; p.addStar (c, 5, r * 0.45f, r, 0.0f); return p; }

Image shrink (const Image& src, int w, int h)
{
    Image out (Image::RGB, w, h, false);
    Image::BitmapData s (src, Image::BitmapData::readOnly), d (out, Image::BitmapData::writeOnly);
    const float kx = (float) src.getWidth() / (float) w, ky = (float) src.getHeight() / (float) h;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
        {
            float r = 0, g = 0, b = 0, t = 0;
            const float x0 = (float) x * kx, x1 = x0 + jmax (1.0f, kx), y0 = (float) y * ky, y1 = y0 + jmax (1.0f, ky);
            for (int j = (int) y0; j < jmin (src.getHeight(), (int) std::ceil (y1)); ++j)
                for (int i = (int) x0; i < jmin (src.getWidth(), (int) std::ceil (x1)); ++i)
                {
                    const float q = (jmin (x1, (float) i + 1) - jmax (x0, (float) i)) * (jmin (y1, (float) j + 1) - jmax (y0, (float) j));
                    const auto c = s.getPixelColour (i, j); r += q * c.getRed(); g += q * c.getGreen(); b += q * c.getBlue(); t += q;
                }
            d.setPixelColour (x, y, Colour ((uint8) roundToInt (r / t), (uint8) roundToInt (g / t), (uint8) roundToInt (b / t)));
        }
    return out;
}
bool onScreen (const Component& c)
{
    for (const Component* p = &c; p != nullptr; p = p->getParentComponent()) { if (dynamic_cast<const AudioProcessorEditor*> (p)) return true; if (! p->isVisible()) return false; }
    return false;
}

float waveAt (int w, float ph)
{
    ph -= std::floor (ph);
    const float tri = ph < 0.5f ? 4.0f * ph - 1.0f : 3.0f - 4.0f * ph, saw = 2.0f * ph - 1.0f;
    switch (w)
    {
        case 0: return tri;
        case 1: return (0.55f * saw + 0.6f * tri) / 0.85f;
        case 2: return saw;
        case 3: return ph < 0.5f ? 1.0f : -1.0f;
        case 4: return ph < 0.3f ? 1.0f : -1.0f;
        case 5: return ph < 0.12f ? 1.0f : -1.0f;
        default: return std::sin (ph * MathConstants<float>::twoPi);
    }
}

Path waveGlyph (int w, Rectangle<float> r)
{
    static const std::vector<std::vector<Point<float>>> pts {
        { { 0, 9 }, { 3, 1 }, { 6, 9 }, { 9, 1 }, { 12, 9 } },
        { { 0, 9 }, { 3, 1 }, { 4, 9 }, { 7, 1 }, { 8, 9 }, { 11, 1 }, { 12, 9 } },
        { { 0, 9 }, { 6, 1 }, { 6, 9 }, { 12, 1 }, { 12, 9 } },
        { { 0, 9 }, { 0, 1 }, { 6, 1 }, { 6, 9 }, { 12, 9 }, { 12, 1 } },
        { { 0, 9 }, { 0, 1 }, { 3.6f, 1 }, { 3.6f, 9 }, { 12, 9 }, { 12, 1 } },
        { { 0, 9 }, { 0, 1 }, { 1.5f, 1 }, { 1.5f, 9 }, { 12, 9 }, { 12, 1 } } };
    Path p; bool first = true;
    for (auto q : pts[(size_t) jlimit (0, 5, w)])
    {
        const Point<float> t (r.getX() + (q.x + 1) / 14 * r.getWidth(), r.getY() + q.y / 10 * r.getHeight());
        if (first) p.startNewSubPath (t); else p.lineTo (t);
        first = false;
    }
    return p;
}

void StaticLayer::paint (Graphics& g)
{
    const float s = jmax (0.1f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (! valid || std::abs (s - scale) > 0.001f)
    {
        cache = Image (Image::RGB, roundToInt ((float) getWidth() * s), roundToInt ((float) getHeight() * s), false);
        Graphics cg (cache); cg.addTransform (AffineTransform::scale (s));
        cg.setImageResamplingQuality (Graphics::highResamplingQuality);
        if (draw) draw (cg);
        scale = s; valid = true;
    }
    g.setImageResamplingQuality (Graphics::lowResamplingQuality);
    g.drawImageTransformed (cache, AffineTransform::scale (1.0f / s));
}

//============================================================================== contexto
void Context::setLearn (int step, const String& p) { learn = step; learnParam = p; if (onLearnChanged) onLearnChanged(); }

void Context::assignMacro (int m)
{
    if (learn != 2 || learnParam.isEmpty()) return;
    proc.pushHistory();
    proc.mod->setRoute (ModMatrix::macro1 + m, learnParam, 0.25f);
    setLearn (1);
}

void Context::knobTapped (Knob& k)
{
    if (learn == 1 && k.canLearn()) setLearn (2, k.id);
    else if (learn == 2 && k.style.macro >= 0) assignMacro (k.style.macro);
}

void Context::syncTimeline()
{
    auto& tl = proc.timeline; auto now = SoundGenerator::capture (proc.state); auto& st = proc.state.state;
    if (tl.locate (now)) { st.setProperty (presetName, tl.all()[(size_t) tl.current()].name, nullptr); return; }
    const String name = st.getProperty (presetName).toString();
    if (tl.all().empty()) { tl.push ({ 'I', i18n::pick ("INICIO", "START"), name.isEmpty() ? i18n::pick ("Sonido inicial", "Init sound") : name, name, std::move (now) }); return; }
    std::map<String, float> before; for (auto& [id, v] : tl.all()[(size_t) tl.current()].sound) before[id] = v;
    int n = 0; String first;
    for (auto& [id, v] : now) { auto it = before.find (id); if (it == before.end() || std::abs (it->second - v) > 1.0e-4f) { ++n; if (first.isEmpty()) first = id; } if (it != before.end()) before.erase (it); }
    for (auto& [id, v] : before) { ++n; if (first.isEmpty()) first = id; }
    const String what = n == 1 ? (first.startsWithChar ('@') ? i18n::pick ("Modulación", "Modulation") : nameOf (first)) : String (n) + i18n::pick (" controles", " controls");
    tl.push ({ 'E', i18n::pick ("EDITADO", "EDITED"), what, name, std::move (now) });
}
void Context::act (juce_wchar kind, const String& title, const std::function<void()>& what, const std::function<String()>& sub, const String& newName)
{
    syncTimeline(); what();
    if (newName.isNotEmpty()) proc.state.state.setProperty (presetName, newName, nullptr);
    auto now = SoundGenerator::capture (proc.state);
    if (! proc.timeline.locate (now)) proc.timeline.push ({ kind, title, sub ? sub() : String(), proc.state.state.getProperty (presetName).toString(), std::move (now) });
    if (onSound) onSound();
}
void Context::refreshLocks()
{
    locks = SoundGenerator::parseLocks (proc.state.state.getProperty (ids::locks).toString());
    for (auto* k : knobs) if (const bool l = isLocked (k->id); l != k->locked) { k->locked = l; k->repaint(); }
}
void Context::setLock (const String& id, bool on) { proc.setLocked (id, on); refreshLocks(); }

Path padlock (Rectangle<float> r)
{
    Path p; const float w = r.getWidth(), h = r.getHeight(); p.addRoundedRectangle (r.getX(), r.getY() + h * 0.44f, w, h * 0.56f, w * 0.13f);
    Path a; a.startNewSubPath (r.getX() + w * 0.2f, r.getY() + h * 0.48f); a.lineTo (r.getX() + w * 0.2f, r.getY() + h * 0.32f); a.addCentredArc (r.getCentreX(), r.getY() + h * 0.32f, w * 0.3f, h * 0.27f, 0, -MathConstants<float>::halfPi, MathConstants<float>::halfPi); a.lineTo (r.getX() + w * 0.8f, r.getY() + h * 0.48f);
    PathStrokeType (w * 0.16f).createStrokedPath (a, a); p.addPath (a); return p;
}

String Context::nameOf (const String& id) const
{
    auto it = names.find (id);
    if (it != names.end()) return it->second;
    return help::tooltip (id).upToFirstOccurrenceOf ("\n", false, false);
}

//============================================================================== perilla
/** Cuerpo de la perilla (falda moleteada + tapa de metal cepillado), calculado una vez por tamano real. */
static Image knobBody (int px, bool gold)
{
    static std::map<int, Image> cache;
    auto& img = cache[px * 2 + (gold ? 1 : 0)];
    if (img.isValid()) return img;
    img = Image (Image::ARGB, px, px, true);
    const Colour metal[] = { Colour (0xff8f8b84), Colour (0xffe9e4d9), Colour (0xff7b7770), Colour (0xffd6d0c4), Colour (0xff8a867f), Colour (0xfff1ece1), Colour (0xff827e78), Colour (0xffd0cabe), Colour (0xff8f8b84) };
    const Colour brass[] = { Colour (0xff8d6a2c), Colour (0xfff3d58a), Colour (0xff7a5a22), Colour (0xffe6c271), Colour (0xff8b6a2b), Colour (0xfff8e2a0), Colour (0xff80601f), Colour (0xffe2bd6a), Colour (0xff8d6a2c) };
    const auto* stops = gold ? brass : metal;
    const float S = (float) px, c = S * 0.5f, R = S * 0.35f, r = S * 0.27f, one = jmax (1.0f, S / 80.0f);
    Image::BitmapData d (img, Image::BitmapData::writeOnly);
    for (int y = 0; y < px; ++y)
        for (int x = 0; x < px; ++x)
        {
            const float dx = (float) x + 0.5f - c, dy = (float) y + 0.5f - c, q = std::sqrt (dx * dx + dy * dy);
            float deg = radiansToDegrees (std::atan2 (dx, -dy)); if (deg < 0) deg += 360.0f;
            Colour out = Colours::transparentBlack;
            // sombra debajo de la falda
            const float sq = std::sqrt (dx * dx + (dy - S * 0.055f) * (dy - S * 0.055f));
            out = Colours::black.withAlpha (0.8f * jlimit (0.0f, 1.0f, (R + S * 0.09f - sq) / (S * 0.12f)));
            const float edge = jlimit (0.0f, 1.0f, R + one + 0.5f - q);
            if (edge > 0) out = out.overlaidWith (Colours::black.withAlpha (edge));
            const float sk = jlimit (0.0f, 1.0f, R + 0.5f - q);
            if (sk > 0)
            {
                const float aa = jlimit (0.0f, 1.0f, 0.5f + (std::fmod (deg, 10.0f) - 5.0f) * degreesToRadians (1.0f) * q);   // borde suave de cada diente
                const float wrap = jlimit (0.0f, 1.0f, 0.5f + (10.0f - std::fmod (deg, 10.0f)) * degreesToRadians (1.0f) * q);
                Colour k = Colour (0xff141210).interpolatedWith (Colour (0xff343029), jmin (aa, wrap));
                if (q > R - 2 * one) k = k.interpolatedWith (Colours::black, 0.55f);
                out = out.overlaidWith (k.withAlpha (sk));
            }
            const float cp = jlimit (0.0f, 1.0f, r + 0.5f - q);
            if (cp > 0)
            {
                float t = std::fmod (deg - 10.0f + 360.0f, 360.0f) / 45.0f; const int i = jlimit (0, 7, (int) t);
                Colour k = stops[i].interpolatedWith (stops[i + 1], t - (float) i);
                const float hx = dx + S * 0.0864f, hy = dy + S * 0.119f;                     // reflejo arriba a la izquierda
                const float h = jlimit (0.0f, 1.0f, 1.0f - std::sqrt (hx * hx + hy * hy) / (S * 0.29f));
                k = k.overlaidWith (Colours::white.withAlpha ((gold ? 0.7f : 0.6f) * h));
                k = k.overlaidWith (Colours::black.withAlpha (0.35f * jlimit (0.0f, 1.0f, (dy - r * 0.62f) / (r * 0.4f))));
                if (q > r - one) k = k.overlaidWith (Colours::black.withAlpha (0.55f));
                out = out.overlaidWith (k.withAlpha (cp));
            }
            d.setPixelColour (x, y, out);
        }
    return img;
}

static constexpr float padX = 26.0f, padTop = 18.0f;

Knob::Knob (Context& c, const String& pid, KnobStyle s)
    : id (pid), style (std::move (s)), ctx (c), param (*c.proc.state.getParameter (pid)),
      attachment (param, [this] (float real)
      {
          v = param.convertTo0to1 (real);
          repaint();
          if (onChange) onChange();
      }, nullptr)
{
    if (auto* ch = dynamic_cast<AudioParameterChoice*> (&param)) steps = ch->choices.size();
    if (auto* in = dynamic_cast<AudioParameterInt*> (&param)) intSteps = in->getRange().getLength();
    getProperties().set ("help", pid);
    setMouseCursor (MouseCursor::UpDownResizeCursor);
    ctx.knobs.push_back (this);
    ctx.names[pid] = style.shortName.isNotEmpty() ? style.shortName : style.label;
    v = param.getValue();
    setRoutes(); locked = c.isLocked (pid);
}

Knob::~Knob() { ctx.knobs.erase (std::remove (ctx.knobs.begin(), ctx.knobs.end(), this), ctx.knobs.end()); }

bool Knob::canLearn() const { return style.macro < 0 && ctx.proc.mod->canModulate (id) && ! id.startsWith ("macro_") && ! id.startsWith ("mod_"); }

void Knob::place (float x, float y)
{
    const float w = jmax (style.size + padX * 2, 112.0f), h = padTop + style.size + (style.showLabel ? 5.0f + style.labelPx * 1.2f : 0.0f) + style.valuePx + 4.0f;
    setBounds (Rectangle<float> (x - w * 0.5f, y - padTop, w, h).toNearestInt());
}
Rectangle<float> Knob::local() const { return { ((float) getWidth() - style.size) * 0.5f, padTop, style.size, style.size }; }
Rectangle<float> Knob::face() const { return local() + getPosition().toFloat(); }
Rectangle<float> Knob::valueArea() const
{
    const float y = padTop + style.size + (style.showLabel ? 5.0f + style.labelPx * 1.2f : 0.0f);
    return { 0, y, (float) getWidth(), style.valuePx + 2.0f };
}

String Knob::valueText() const { return i18n::tr (param.getCurrentValueAsText()); }

void Knob::setRoutes() { routes = ctx.proc.mod->routesFor (id); dots.assign (routes.size(), 0.0f); for (size_t i = 0; i < routes.size(); ++i) dots[i] = dotPos (routes[i]); repaint(); }
float Knob::dotPos (const ModMatrix::Route& r) const { return jlimit (0.0f, 1.0f, v + r.depth * ctx.proc.mod->sourceValue (r.source)); }

void Knob::animate()
{
    bool dirty = false;
    for (size_t i = 0; i < routes.size(); ++i)
    {
        const float d = dotPos (routes[i]);
        if (std::abs (d - dots[i]) > 0.004f) { dots[i] = d; dirty = true; }
    }
    if (dirty) repaint (local().expanded (style.size * 0.16f + 4.0f).getSmallestIntegerContainer());
}

void Knob::paint (Graphics& g)
{
    const auto f = local();
    const float S = style.size, u = S / 100.0f;
    const auto c = f.getCentre();
    auto arc = [&] (float a, float b, float r, float w, Colour col)
    {
        Path p; p.addCentredArc (c.x, c.y, r * u, r * u, 0, ang (jmin (a, b)), ang (jmax (a, b)), true);
        g.setColour (col); g.strokePath (p, PathStrokeType (w * u, PathStrokeType::curved, PathStrokeType::rounded));
    };

    if (pulse > 0.0f) { g.setColour (col::mustardHi.withAlpha (0.45f * pulse)); g.fillEllipse (f.expanded (6)); }
    if (dropTarget) { g.setColour (dropColour); g.drawEllipse (f.expanded (4), 2.0f); }

    g.setColour (Colour (0xff5b4a30));
    for (int i = 0; i <= 10; ++i)
        g.drawLine (Line<float> (c.getPointOnCircumference (47.5f * u, ang ((float) i / 10)), c.getPointOnCircumference (50.5f * u, ang ((float) i / 10))), 1.4f * u);
    arc (0, 1, 44, 7, Colours::black);
    arc (0, 1, 44, 4, Colour (0xff2a2018));
    const float from = style.bipolar ? 0.5f : 0.0f;
    if (std::abs (v - from) > 0.002f)
    {
        arc (from, v, 44, 9.0f, style.accent.withAlpha (0.16f));
        arc (from, v, 44, 4.6f, style.accent);
    }

    // un anillo por modulacion, con el color de su fuente y el punto en vivo
    for (size_t i = 0; i < routes.size() && i < 3; ++i)
    {
        const float r = 55.0f + (float) i * 5.0f;
        const auto mc = ModMatrix::sourceColour (routes[i].source);
        arc (0, 1, r, 4, Colours::black.withAlpha (0.55f));
        const bool bi = routes[i].source >= ModMatrix::lfo1;
        arc (jlimit (0.0f, 1.0f, bi ? v - routes[i].depth : v), jlimit (0.0f, 1.0f, v + routes[i].depth), r, 3.2f, mc.withAlpha (0.8f));
        const auto p = c.getPointOnCircumference (r * u, ang (dots[i]));
        g.setColour (Colours::black); g.fillEllipse (Rectangle<float> (8.8f * u, 8.8f * u).withCentre (p));
        g.setColour (mc.brighter (0.2f)); g.fillEllipse (Rectangle<float> (6.8f * u, 6.8f * u).withCentre (p));
    }

    const float scale = jmax (0.1f, g.getInternalContext().getPhysicalPixelScaleFactor());
    g.drawImage (knobBody (roundToInt (S * scale), style.gold), f);
    {
        Graphics::ScopedSaveState ss (g);
        g.addTransform (AffineTransform::rotation (ang (v), c.x, c.y));
        const float pw = jmax (3.0f, std::round (S * 0.055f));
        Rectangle<float> p (c.x - pw * 0.5f, f.getY() + S * 0.171f, pw, S * 0.26f);
        g.setColour (Colours::black); g.fillRoundedRectangle (p.expanded (1), 2.5f);
        g.setColour (Colour (0xfffff4d8)); g.fillRoundedRectangle (p, 1.5f);
    }

    // selectores por pasos: opciones alrededor
    if (steps > 1 && (style.waveRing || ! style.ring.isEmpty()))
    {
        const int cur = roundToInt (v * (float) (steps - 1));
        for (int i = 0; i < steps; ++i)
        {
            const auto p = c.getPointOnCircumference (S * 0.5f + 11.0f, ang ((float) i / (float) (steps - 1)));
            const auto cc = i == cur ? col::mustardHi : col::soft;
            if (style.waveRing) { g.setColour (cc); g.strokePath (waveGlyph (i, Rectangle<float> (14, 11).withCentre (p)), PathStrokeType (1.4f)); }
            else v2::text (g, style.ring[i], Rectangle<float> (30, 14).withCentre (p), Face::c700, 11, cc, Justification::centred, 0.0f);
        }
    }

    if (style.showLabel)
        v2::text (g, style.label, { 0, f.getBottom() + 5, (float) getWidth(), style.labelPx * 1.2f }, Face::c700, style.labelPx, col::cream, Justification::centred, 0.06f);
    if (style.ring.isEmpty() && ! style.waveRing && style.showValue && editor == nullptr)
        v2::text (g, valueText(), valueArea(), Face::c700, style.valuePx, col::mustardHi, Justification::centred, 0.03f);

    // insignias: fuente (A..D, 1, 2) a la derecha, macro (M1..M8) a la izquierda
    int nMod = 0, nMac = 0; const ModMatrix::Route* mod = nullptr; const ModMatrix::Route* mac = nullptr;
    for (auto& r : routes) if (ModMatrix::isMacro (r.source)) { ++nMac; if (! mac) mac = &r; } else { ++nMod; if (! mod) mod = &r; }
    auto badge = [&] (const String& t, Colour bg, bool left)
    {
        const float w = jmax (17.0f, textW (t, Face::c700, 11, 0) + 9.0f);
        Rectangle<float> b (left ? f.getX() - 5 : f.getRight() + 4 - w, f.getY() - 4, w, 17);
        g.setColour (Colours::black); g.fillRoundedRectangle (b.translated (0, 1), 8.5f);
        g.setColour (bg); g.fillRoundedRectangle (b, 8.5f);
        v2::text (g, t, b, Face::c700, 11, col::ink, Justification::centred, 0.0f);
    };
    if (mod) badge (nMod > 1 ? String (nMod) : ModMatrix::sourceName (mod->source).getLastCharacters (1), ModMatrix::sourceColour (mod->source), false);
    if (locked) { Rectangle<float> b (f.getX() - 5, f.getBottom() - 14, 17, 17); g.setColour (Colours::black); g.fillEllipse (b.expanded (1)); g.setColour (col::mustard); g.fillEllipse (b); g.setColour (col::ink); g.fillPath (padlock (b.reduced (5, 3.6f))); }
    if (mac) badge (nMac > 1 ? "M" + String (nMac) + "x" : ModMatrix::sourceName (mac->source), col::cream, true);
}

bool Knob::hitTest (int x, int y)
{
    const Point<float> p ((float) x, (float) y);
    return local().expanded (3).contains (p) || (valueArea().reduced (22, 0).withTop (local().getBottom()).contains (p) && style.ring.isEmpty() && ! style.waveRing);
}

void Knob::setNorm (float n, bool gesture)
{
    n = jlimit (0.0f, 1.0f, n);
    if (steps > 1) n = std::round (n * (float) (steps - 1)) / (float) (steps - 1);
    if (gesture) attachment.setValueAsPartOfGesture (param.convertFrom0to1 (n));
    else attachment.setValueAsCompleteGesture (param.convertFrom0to1 (n));
}

void Knob::mouseDown (const MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;            // el menu lo abre el editor
    dragging = true; moved = false; dragV = v; lastY = e.position.y;
    if (ctx.learn == 0) { ctx.proc.pushHistory(); attachment.beginGesture(); }
}

void Knob::mouseDrag (const MouseEvent& e)
{
    if (! dragging || ctx.learn != 0) return;
    const float dy = lastY - e.position.y; lastY = e.position.y;
    if (std::abs (e.getDistanceFromDragStartY()) > 2) moved = true;
    if (! moved) return;
    dragV = jlimit (0.0f, 1.0f, dragV + dy / (e.mods.isShiftDown() ? 1400.0f : (steps > 1 ? 90.0f : 190.0f)));
    setNorm (dragV, true);
}

void Knob::mouseUp (const MouseEvent& e)
{
    if (! dragging || e.mods.isPopupMenu()) return;
    dragging = false;
    if (ctx.learn == 0) attachment.endGesture(); else ctx.knobTapped (*this);
}

void Knob::mouseDoubleClick (const MouseEvent& e) { if (! e.mods.isPopupMenu() && ctx.learn == 0) editValue(); }

void Knob::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w)
{
    const float d = (w.isReversed ? -w.deltaY : w.deltaY);
    if (std::abs (d) < 0.001f) return;
    setNorm (v + (steps > 1 ? (d > 0 ? 1.0f : -1.0f) / (float) (steps - 1) : (intSteps > 0 ? (d > 0 ? 1.0f : -1.0f) / (float) intSteps : jlimit (-0.05f, 0.05f, d * 0.1f))), false);
}

void Knob::resetValue() { ctx.proc.pushHistory(); setNorm (param.getDefaultValue(), false); }

/** Entiende 400, 2k, 350 ms, 1.2 s, -3 st, 40%... */
static double canon (String s)
{
    s = s.toLowerCase().replaceCharacter (',', '.').trim();
    double n = s.retainCharacters ("0123456789.+-").getDoubleValue();
    if (s.containsChar ('k')) n *= 1000.0;
    if (s.endsWithChar ('s') && ! s.endsWith ("ms")) n *= 1000.0;
    return n;
}

void Knob::setFromText (const String& t)
{
    if (! t.containsAnyOf ("0123456789")) return;
    const bool time = param.getCurrentValueAsText().endsWithChar ('s');   // sin unidad en un tiempo = ms
    const double target = canon (t); ignoreUnused (time);
    double best = 1e18; float bv = v;
    for (int i = 0; i <= 4000; ++i)
    {
        const float n = (float) i / 4000.0f;
        const double d = std::abs (canon (param.getText (n, 64)) - target);
        if (d < best) { best = d; bv = n; }
    }
    ctx.proc.pushHistory(); setNorm (bv, false);
}

void Knob::editValue()
{
    if (! style.ring.isEmpty() || style.waveRing) return;
    editor = std::make_unique<TextEditor>();
    editor->setFont (font (Face::c700, 14, 0.03f)); editor->setJustification (Justification::centred);
    editor->setColour (TextEditor::backgroundColourId, Colours::black);
    editor->setColour (TextEditor::textColourId, col::mustardHi);
    editor->setColour (TextEditor::focusedOutlineColourId, col::mustard);
    editor->setIndents (2, 0);
    editor->setBounds (valueArea().withSizeKeepingCentre (72, 18).toNearestInt());
    editor->setText (valueText(), false); addAndMakeVisible (*editor);
    auto close = [safe = SafePointer<Knob> (this)] (bool ok)
    {
        MessageManager::callAsync ([safe, ok] { if (safe && safe->editor) { auto t = safe->editor->getText(); safe->editor = nullptr; if (ok) safe->setFromText (t); safe->repaint(); } });
    };
    editor->onReturnKey = [close] { close (true); };
    editor->onEscapeKey = [close] { close (false); };
    editor->onFocusLost = [close] { close (true); };
    editor->grabKeyboardFocus(); editor->selectAll();
    repaint();
}

//============================================================================== botones
FxSwitch::FxSwitch (Context& c, int f, Component& k) : ctx (c), fx (f), knob (k),
    att (*c.proc.state.getParameter (ids::fx (f)), [this] (float x) { v = x > 0.5f; update(); }, nullptr),
    bypass (*c.proc.state.getParameter (ids::fxBypass), [this] (float x) { clean = x > 0.5f; update(); }, nullptr)
{ getProperties().set ("help", ids::fx (f)); setMouseCursor (MouseCursor::PointingHandCursor); att.sendInitialUpdate(); bypass.sendInitialUpdate(); }
void FxSwitch::update() { knob.setAlpha (v && ! clean ? 1.0f : 0.42f); repaint(); }
void FxSwitch::mouseDown (const MouseEvent& e) { if (e.mods.isPopupMenu() || ctx.learn != 0) return; ctx.proc.pushHistory(); att.setValueAsCompleteGesture (v ? 0.0f : 1.0f); }
void FxSwitch::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (1); const bool lit = v && ! clean; g.setColour (Colours::black); g.fillRoundedRectangle (b, 4); g.setColour (lit ? col::mustard : Colour (0xff5b4a30)); g.drawRoundedRectangle (b.reduced (0.5f), 4, 1);
    Rectangle<float> led = Rectangle<float> (6, 6).withCentre ({ b.getX() + 8, b.getCentreY() }); if (lit) { g.setColour (Colour (0x66ff3a1a)); g.fillEllipse (led.expanded (2.5f)); } g.setColour (Colour (lit ? 0xffff5a3a : 0xff3a1510)); g.fillEllipse (led);
    v2::text (g, v ? "ON" : "OFF", b.withTrimmedLeft (13), Face::c700, 11, lit ? col::mustardHi : col::dim, Justification::centred, 0.03f);
}
String Context::rolesText() const { String t; for (int e = 0; e < numEngines; ++e) if (proc.state.getParameter (ids::engineOn (e))->getValue() > 0.5f) { if (roles[(size_t) e] == Role::none) return {}; t << String::charToString ((juce_wchar) (char) roles[(size_t) e]); } return t.length() > 1 ? t : String(); }

void Btn::paintButton (Graphics& g, bool over, bool down)
{
    auto b = getLocalBounds().toFloat();
    const String t = getButtonText();
    if (look == Look::swtch)
    {
        Rectangle<float> t0 (0, b.getCentreY() - 11, 44, 22);
        g.setColour (Colours::black); g.fillRoundedRectangle (t0, 11);
        if (getToggleState()) { g.setColour (accent); g.fillRoundedRectangle (t0, 11); }
        Rectangle<float> k (getToggleState() ? 25.0f : 3.0f, t0.getY() + 3, 16, 16);
        g.setGradientFill (ColourGradient::vertical (Colour (0xffefe9dc), k.getY(), Colour (0xff8f897d), k.getBottom())); g.fillEllipse (k);
        v2::text (g, i18n::tr (getToggleState() ? "ENCENDIDO" : "APAGADO"), b.withTrimmedLeft (51), Face::c700, 13, col::cream, Justification::centredLeft, 0.06f);
        return;
    }
    if (look == Look::tab)
    {
        const bool on = getToggleState();
        Path p; p.addRoundedRectangle (b.getX(), b.getY(), b.getWidth(), b.getHeight(), 5, 5, false, false, true, true);
        g.setColour (Colour (on ? 0xff2a1c10 : 0xff0a0705)); g.fillPath (p);
        g.setColour (col::line); g.strokePath (p, PathStrokeType (1));
        v2::text (g, t, b, Face::c700, 12.5f, on ? col::mustardHi : (over ? col::cream2 : col::dim), Justification::centred, 0.06f);
        return;
    }
    if (look == Look::sel)
    {
        g.setColour (Colour (0xff120c08)); g.fillRoundedRectangle (b, 4);
        g.setColour (Colour (over ? 0xff6b4b24 : 0xff4a3520)); g.drawRoundedRectangle (b.reduced (0.5f), 4, 1);
        g.setFont (font (Face::c700, 12.5f, 0.03f)); g.setColour (col::cream);
        g.drawFittedText (t, b.withTrimmedLeft (7).withTrimmedRight (17).toNearestInt(), Justification::centredLeft, 1, 0.75f);
        g.setColour (col::mustard); g.fillPath (arrow ({ b.getRight() - 14, b.getCentreY() - 3, 8, 6 }, 2));
        return;
    }
    if (look == Look::mode)
    {
        const bool on = getToggleState();
        if (on)
        {
            g.setGradientFill (ColourGradient::vertical (Colour (0xff2a1c10), 0, Colour (0xff150e08), b.getBottom())); g.fillRoundedRectangle (b, 4);
            g.setColour (Colour (0xff5b4126)); g.drawRoundedRectangle (b.reduced (0.5f), 4, 1);
        }
        g.setImageResamplingQuality (Graphics::highResamplingQuality);
        g.drawImage (theme::image (on ? "mode_led_on_png" : "mode_led_off_png"), { 6, b.getCentreY() - 11, 22, 22 });
        v2::text (g, i18n::tr (t), b.withTrimmedLeft (35).translated (0, 1), Face::bebas, 21, on ? col::mustardHi : (over ? col::cream2 : col::dim), Justification::centredLeft, 0.04f);
        return;
    }
    const bool gold = lit || look == Look::bigLit || getToggleState();
    const bool big = look == Look::big || look == Look::bigLit;
    b = b.withTrimmedBottom (3);
    g.setColour (Colours::black); g.fillRoundedRectangle (b.translated (0, big ? 3.0f : 2.0f), 6);
    if (down) b = b.translated (0, 1);
    g.setGradientFill (ColourGradient::vertical (Colour (gold ? 0xffffd96e : 0xff2a1d12), b.getY(), Colour (gold ? 0xffe6a523 : 0xff140d08), b.getBottom()));
    g.fillRoundedRectangle (b, 5);
    if (over) { g.setColour (Colours::white.withAlpha (0.06f)); g.fillRoundedRectangle (b, 5); }
    g.setColour (gold ? Colours::black : Colour (0xff4a3520)); g.drawRoundedRectangle (b.reduced (0.5f), 5, 1);
    g.setColour (Colour (0x1fffdca0)); g.drawHorizontalLine ((int) b.getY() + 1, b.getX() + 5, b.getRight() - 5);
    const auto c = gold ? col::ink : (isEnabled() ? col::cream : col::faint);
    if (icon == 0 || icon == 1)       // deshacer / rehacer
    {
        Path p; const float s = icon == 0 ? 1.0f : -1.0f; const auto o = b.getCentre();
        p.addCentredArc (o.x, o.y + 1, 5.5f, 5.5f, 0, s * degreesToRadians (-70.0f), s * degreesToRadians (150.0f), true);
        g.setColour (c); g.strokePath (p, PathStrokeType (1.8f));
        Path h; h.addTriangle (o.x - s * 9.0f, o.y + 0.5f, o.x - s * 2.0f, o.y + 0.5f, o.x - s * 5.6f, o.y - 6.0f);
        h.applyTransform (AffineTransform::rotation (s * degreesToRadians (-150.0f), o.x - s * 5.5f, o.y - 2.0f)); g.fillPath (h);
        return;
    }
    auto tb = b;
    if (icon == 3) { g.setColour (c); g.fillPath (arrow ({ b.getX() + 12, b.getCentreY() - 5, 9, 10 }, 1)); tb = b.withTrimmedLeft (18); }
    if (icon == 4) { g.setColour (c); g.fillRect (b.getX() + 12, b.getCentreY() - 4.5f, 9.0f, 9.0f); tb = b.withTrimmedLeft (18); }
    if (icon == 5) { Rectangle<float> d = Rectangle<float> (16, 16).withCentre (b.getCentre()); g.setColour (c); g.fillRoundedRectangle (d, 3.5f); g.setColour (gold ? col::mustardHi : Colour (0xff1c120b)); for (auto o : { Point<float> (-4, -4), { 4, -4 }, { 0, 0 }, { -4, 4 }, { 4, 4 } }) g.fillEllipse (Rectangle<float> (3.4f, 3.4f).withCentre (d.getCentre() + o)); return; }
    if (icon == 6) { g.setColour (c); g.fillPath (arrow ({ b.getRight() - 18, b.getCentreY() - 4, 7, 8 }, 1)); tb = b.withTrimmedRight (13); }
    if (icon == 2) { g.setColour (c); g.fillPath (arrow ({ b.getX() + 11, b.getCentreY() - 4, 7, 8 }, 0)); tb = b.withTrimmedLeft (13); }
    v2::text (g, t, tb.translated (0, big ? 1.0f : 0.0f), big ? Face::bebas : Face::c700, px, c, Justification::centred, 0.05f);
}

void Bar::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (Colours::black); g.fillRoundedRectangle (b, 4);
    auto in = b.reduced (3);
    const float top = in.getBottom() - in.getHeight() * v;
    g.setColour (c);
    for (float y = in.getBottom(); y > top + 0.5f; y -= 7.0f)
        g.fillRect (Rectangle<float>::leftTopRightBottom (in.getX(), jmax (top, y - 5.0f), in.getRight(), y));
}
}
