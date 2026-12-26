#include "Teacher2.h"
#include "Design2.h"
#include "../UI/Theme.h"
#include "../Help/Help.h"
#include "../Help/I18n.h"

namespace flipper::v2
{
using namespace juce;
static String u8 (const char* s) { return String::fromUTF8 (s); }
static String pk (const char* a, const char* b) { return i18n::pick (a, b); }
static const Colour redInk { 0xff8e1414 };

//============================================================================== leccion
void LessonRun::start (const teach::Lesson& l, const std::vector<const teach::Modifier*>& ms)
{
    lesson = &l; steps.clear(); at = 0;
    steps.push_back ({ {}, teach::greeting (l.engine), pk (l.blurbEs, l.blurbEn), {} });
    auto add = [this] (const teach::Step& s) { steps.push_back ({ s.target, pk (s.titleEs, s.titleEn), pk (s.es, s.en), s.conds }); };
    for (auto& s : l.steps) add (s);
    for (auto* m : ms) { bool dup = false; for (auto& s : l.steps) dup |= String (s.target) == m->step.target; if (! dup) add (m->step); }
    steps.push_back ({ "ui:favorite", pk ("¡LISTO!", "DONE!"), pk ("Ahora es tuyo: cambialo, rompelo, sumale otro motor. Si te gusta, guardalo con FAVORITO.", "Now it's yours: change it, break it, add another engine. If you like it, save it with FAVORITE."), {} });
    if (onChange) onChange();
}
void LessonRun::stop() { lesson = nullptr; steps.clear(); at = 0; if (onChange) onChange(); }
String LessonRun::title() const { return lesson != nullptr ? pk (lesson->titleEs, lesson->titleEn) : String(); }
void LessonRun::go (int d) { if (! active()) return; if (at + d >= count()) { stop(); return; } at = jmax (0, at + d); if (onChange) onChange(); }

bool LessonRun::met (const teach::Cond& c) const
{
    const String id (c.param); if (id == "@note") return ctx.proc.getHeldNotes() > 0;
    auto* p = ctx.proc.state.getParameter (id); if (p == nullptr) return true;
    const float v = p->convertFrom0to1 (p->getValue());
    if (dynamic_cast<AudioParameterChoice*> (p) || dynamic_cast<AudioParameterInt*> (p) || dynamic_cast<AudioParameterBool*> (p)) { const int i = roundToInt (v); return i >= roundToInt (c.lo) && i <= roundToInt (c.hi); }
    const float eps = (c.hi - c.lo) * 0.002f; return v >= c.lo - eps && v <= c.hi + eps;
}
bool LessonRun::satisfied() const { if (! active()) return false; for (auto& c : step().conds) if (! met (c)) return false; return true; }
void LessonRun::showMe()
{
    if (! active()) return; ctx.proc.pushHistory();
    for (auto& c : step().conds) if (auto* p = ctx.proc.state.getParameter (c.param)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (c.set)); p->endChangeGesture(); }
}
String LessonRun::status (bool& ok) const
{
    ok = false; if (! active()) return {};
    for (auto& c : step().conds)
    {
        if (met (c)) continue;
        const String id (c.param); if (id == "@note") return pk ("TOCÁ UNA NOTA EN TU TECLADO", "PLAY A NOTE ON YOUR KEYBOARD");
        auto* p = ctx.proc.state.getParameter (id); if (p == nullptr) continue;
        auto txt = [p] (float r) { return i18n::tr (p->getText (p->convertTo0to1 (r), 24)); };
        const String n = ctx.nameOf (id); const float v = p->convertFrom0to1 (p->getValue()); auto* ch = dynamic_cast<AudioParameterChoice*> (p);
        if (dynamic_cast<AudioParameterBool*> (p) || (ch != nullptr && ch->choices.size() == 2 && ch->choices[1] == u8 ("SÍ"))) return n + ": " + (c.set > 0.5f ? pk ("PRENDELO", "TURN IT ON") : pk ("APAGALO", "TURN IT OFF"));
        if (ch != nullptr) return n + ": " + pk ("ELEGÍ ", "PICK ") + txt (c.set);
        const String want = txt (c.lo) == txt (c.hi) ? txt (c.lo) : txt (c.lo) + pk (" a ", " to ") + txt (c.hi);
        return n + ": " + txt (v) + u8 (" · ") + pk ("BUSCÁ ", "AIM FOR ") + want + u8 (" · ") + (v < c.lo ? pk ("MÁS ARRIBA", "HIGHER") : pk ("MÁS ABAJO", "LOWER"));
    }
    ok = true; return step().conds.empty() ? String() : pk ("¡ESO ES!", "THAT'S IT!");
}

//============================================================================== burbuja
float bubbleText (Graphics* g, Rectangle<float> r, const String& head, const String& title, const String& body, float px, int maxLines)
{
    float y = r.getY(); auto line = [&] (const String& t, Face f, float p, Colour c) { if (t.isEmpty()) return; if (g) { g->setFont (font (f, p, 0.02f)); g->setColour (c); g->drawFittedText (t, Rectangle<float> (r.getX(), y, r.getWidth(), p + 4).toNearestInt(), Justification::centredLeft, 1, 0.75f); } y += p + 5; };
    line (head, Face::c700, px - 0.5f, redInk); line (title, Face::c700, px + 1.5f, col::ink);
    AttributedString a; a.append (body, font (Face::s500, px), col::ink); a.setWordWrap (AttributedString::byWord); TextLayout t; t.createLayout (a, r.getWidth());
    if (t.getNumLines() > maxLines)      // en LAB entra un resumen; el texto entero esta en el cartel
    {
        String s = body; while (s.isNotEmpty()) { s = s.upToLastOccurrenceOf (" ", false, false); AttributedString b; b.append (s.trimCharactersAtEnd (",.:; ") + u8 ("…"), font (Face::s500, px), col::ink); b.setWordWrap (AttributedString::byWord); t.createLayout (b, r.getWidth()); if (t.getNumLines() <= maxLines) break; }
    }
    if (g) t.draw (*g, { r.getX(), y, r.getWidth(), t.getHeight() + 4 });
    return y + t.getHeight() - r.getY();
}
void bubble (Graphics& g, Rectangle<float> r, Point<float> tip)
{
    Path p; p.addRoundedRectangle (r, 9); if (! tip.isOrigin()) { Path t; t.addTriangle (r.getX() + 1, tip.y - 8, r.getX() + 1, tip.y + 8, tip.x, tip.y); p.addPath (t); }
    g.setColour (Colours::black.withAlpha (0.6f)); g.fillPath (p, AffineTransform::translation (0, 3)); g.setColour (col::cream); g.fillPath (p);
}
void portrait (Graphics& g, Rectangle<float> r, int e)
{
    g.setColour (Colours::black); g.fillRoundedRectangle (r.expanded (4), 10); g.setColour (Colour (0xffa87a2e)); g.fillRoundedRectangle (r.expanded (3), 9); g.setColour (Colours::black); g.fillRoundedRectangle (r.expanded (1.5f), 8);
    Graphics::ScopedSaveState s (g); Path c; c.addRoundedRectangle (r, 7); g.reduceClipRegion (c);
    auto src = theme::image (engines()[(size_t) e].portrait); const float ar = r.getWidth() / r.getHeight(); const int w = jmin (src.getWidth(), roundToInt ((float) src.getHeight() * ar)), h = jmin (src.getHeight(), roundToInt ((float) w / ar));
    g.drawImage (shrink (src.getClippedImage ({ (src.getWidth() - w) / 2, 0, w, h }), realPx (g, r.getWidth()), realPx (g, r.getHeight())), r);
}
void progress (Graphics& g, Rectangle<float> r, float v) { g.setColour (Colours::black); g.fillRoundedRectangle (r, 3); g.setColour (col::mustard); g.fillRoundedRectangle (r.withWidth (jmax (6.0f, r.getWidth() * v)), 3); }

Rectangle<float> placeCard (Rectangle<float> spot, float W, float H)
{
    const Rectangle<float> all (22, 72, 1236, 710); const auto s = spot.expanded (18); auto best = Rectangle<float> (W, H).withCentre (all.getCentre()); float cost = 1.0e9f;
    if (! spot.isEmpty())
        for (auto p : { Point<float> (s.getRight(), spot.getCentreY() - H / 2), { s.getX() - W, spot.getCentreY() - H / 2 }, { spot.getCentreX() - W / 2, s.getBottom() }, { spot.getCentreX() - W / 2, s.getY() - H } })
        { const auto r = Rectangle<float> (p.x, p.y, W, H).constrainedWithin (all); const auto o = r.getIntersection (s); const float k = o.getWidth() * o.getHeight() * 10 + r.getCentre().getDistanceFrom (spot.getCentre()); if (k < cost) { cost = k; best = r; } }
    return best.toNearestInt().toFloat();
}
void spotlight (Graphics& g, Rectangle<float> spot, Rectangle<float> card, float top)
{
    Path sh; sh.addRectangle (0, top, 1280, 800 - top); if (! spot.isEmpty()) sh.addRoundedRectangle (spot.expanded (6), 10); sh.setUsingNonZeroWinding (false); g.setColour (Colours::black.withAlpha (0.62f)); g.fillPath (sh);
    if (! spot.isEmpty()) { for (int i = 3; i > 0; --i) { g.setColour (col::mustardHi.withAlpha (0.13f)); g.drawRoundedRectangle (spot.expanded (6.0f + (float) i * 2.5f), 11, 5); } g.setColour (col::mustardHi); g.drawRoundedRectangle (spot.expanded (6), 10, 2.5f); }
    g.setColour (Colours::black.withAlpha (0.7f)); g.fillRoundedRectangle (card.translated (0, 5).expanded (2), 12); g.setGradientFill (ColourGradient::vertical (Colour (0xff241810), card.getY(), Colour (0xff100a07), card.getBottom())); g.fillRoundedRectangle (card, 10); g.setColour (Colour (0xffa87a2e)); g.drawRoundedRectangle (card.reduced (1), 9, 2);
}

//============================================================================== panel de LAB (344 x 188)
TeacherPanel::TeacherPanel (Context& c, LessonRun& r) : ctx (c), run (r), prev (pk ("ATRÁS", "BACK"), Btn::Look::small), go ("", Btn::Look::small), quit (pk ("SALIR", "EXIT"), Btn::Look::small)
{
    input.setFont (font (Face::s500, 14)); input.setIndents (9, 0); input.setJustification (Justification::centredLeft); input.setTextToShowWhenEmpty (pk ("¿Qué sonido querés armar?", "What sound do you want?"), col::dim);
    input.getProperties().set ("help", "ui:teacher_input"); input.onTextChange = [this] { search(); }; input.onReturnKey = [this] { pick (0); }; addAndMakeVisible (input);
    prev.icon = 2; go.icon = 6; go.lit = true; prev.onClick = [this] { run.go (-1); }; quit.onClick = [this] { run.stop(); };
    go.onClick = [this] { if (run.active() && run.index() == 0) run.go (1); if (run.active() && onGo) onGo(); };
    for (auto* b : { &prev, &go, &quit }) { addChildComponent (*b); b->px = 12.5f; }
    input.setBounds (103, 25, 228, 30); prev.setBounds (103, 146, 62, 31); quit.setBounds (169, 146, 48, 31); go.setBounds (221, 146, 110, 31);
}
void TeacherPanel::setEngine (int e) { engine = e; if (input.getText().isEmpty()) search(); repaint(); }
void TeacherPanel::ask() { if (run.active()) run.stop(); if (isShowing()) input.grabKeyboardFocus(); }
void TeacherPanel::refresh()
{
    const bool on = run.active(); input.setVisible (! on); prev.setVisible (on); go.setVisible (on); quit.setVisible (on);
    if (on) { prev.setEnabled (run.index() > 0); go.setButtonText (run.index() == 0 ? pk ("EMPEZAR", "START") : pk ("VER LA PERILLA", "SEE THE KNOB")); }
    search(); repaint();
}
void TeacherPanel::search()
{
    const auto q = input.getText().trim(); const auto r = teach::search (q); list.clear(); mods = r.modifiers; first = 0;
    if (q.isNotEmpty() && r.understood) list = r.lessons;
    else { for (auto& l : teach::lessons()) if (l.engine == engine && ! l.basics) list.push_back (&l); for (auto& l : teach::lessons()) if (l.basics) list.push_back (&l); }
    repaint();
}
int TeacherPanel::rowAt (Point<int> p) const { const int i = p.x >= 103 && p.y >= 62 && p.y < 158 ? (p.y - 62) / 32 + first : -1; return i < (int) list.size() ? i : -1; }
void TeacherPanel::pick (int i) { if (i >= 0 && i < (int) list.size()) run.start (*list[(size_t) i], mods); }
void TeacherPanel::mouseUp (const MouseEvent& e) { if (! run.active() && ! e.mods.isPopupMenu()) pick (rowAt (e.getPosition())); }
void TeacherPanel::mouseMove (const MouseEvent& e) { const int h = run.active() ? -1 : rowAt (e.getPosition()); if (h != hov) { hov = h; setMouseCursor (h >= 0 ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor); repaint(); } }
void TeacherPanel::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) { const int f = jlimit (0, jmax (0, (int) list.size() - 3), first + (w.deltaY > 0 ? -1 : 1)); if (f != first) { first = f; repaint(); } }
void TeacherPanel::paint (Graphics& g)
{
    const int e = run.active() ? run.get()->engine : engine; const String name = u8 (engines()[(size_t) e].character);
    portrait (g, { 15, 27, 72, 92 }, e); const float px = jmin (20.0f, 20.0f * 82.0f / textW (name, Face::bebas, 20, 0.03f)); v2::text (g, name, { 6, 125, 90, 24 }, Face::bebas, px, accentOf (e), Justification::centred, 0.03f);
    if (run.active())
    {
        bubble (g, { 103, 25, 228, 104 }, { 94, 52 });
        bubbleText (&g, { 112, 30, 210, 96 }, run.title() + u8 (" · ") + pk ("PASO ", "STEP ") + String (run.index() + 1) + pk (" DE ", " OF ") + String (run.count()), run.index() == 0 ? String() : run.step().title, run.index() == 0 ? run.step().title + " " + run.step().text : run.step().text, 13, run.index() == 0 ? 5 : 3);
        progress (g, { 103, 135, 228, 6 }, (float) (run.index() + 1) / (float) run.count()); return;
    }
    for (int k = 0; k < 3 && k + first < (int) list.size(); ++k)
    {
        auto& l = *list[(size_t) (k + first)]; Rectangle<float> r (103, 62.0f + (float) k * 32, 228, 29);
        g.setColour (Colour (k + first == hov ? 0xff2a1c10 : 0xff120c08)); g.fillRoundedRectangle (r, 5); g.setColour (k + first == hov ? col::mustard : col::line); g.drawRoundedRectangle (r.reduced (0.5f), 5, 1);
        g.drawImage (faceImage (l.engine, false, realPx (g, 21)), r.withWidth (21).translated (4, 4).withHeight (21));
        g.setFont (font (Face::c700, 13, 0.03f)); g.setColour (col::cream); g.drawFittedText (pk (l.titleEs, l.titleEn), r.withTrimmedLeft (32).withTrimmedRight (20).toNearestInt(), Justification::centredLeft, 1, 0.7f);
        g.setColour (col::mustard); g.fillPath (arrow ({ r.getRight() - 15, r.getCentreY() - 4, 7, 8 }, 1));
    }
    v2::text (g, String (first + 1) + "-" + String (jmin (first + 3, (int) list.size())) + pk (" DE ", " OF ") + String ((int) list.size()) + pk (" RECETAS · RUEDITA PARA VER MÁS", " RECIPES · SCROLL FOR MORE"), { 103, 160, 228, 16 }, Face::c600, 11, col::dim, Justification::centred, 0.03f);
}

//============================================================================== cartel sobre el control
Coach::Coach (Context& c, LessonRun& r) : ctx (c), run (r), prev (pk ("ATRÁS", "BACK"), Btn::Look::small), show (pk ("MOSTRAME", "SHOW ME"), Btn::Look::small), next ("", Btn::Look::small), quit (pk ("SALIR", "EXIT"), Btn::Look::small)
{
    setBounds (0, 0, 1280, 800); prev.icon = 2; next.icon = 6; next.lit = true;
    prev.onClick = [this] { run.go (-1); }; next.onClick = [this] { run.go (1); }; show.onClick = [this] { run.showMe(); }; quit.onClick = [this] { run.stop(); };
    for (auto* b : { &prev, &show, &next, &quit }) addAndMakeVisible (*b);
}
void Coach::refresh()
{
    if (! run.active()) { setVisible (false); return; }
    spot = locate ? locate().toFloat() : Rectangle<float>(); wasOk = false; okAtEntry = ! run.step().conds.empty() && run.satisfied(); line = run.status (ok);
    const float W = 400, bw = W - 116, th = bubbleText (nullptr, { 0, 0, bw - 24, 0 }, "x", run.step().title, run.step().text, 14.5f), H = jmax (th + 24, 110.0f) + (run.step().conds.empty() ? 62.0f : 88.0f);
    card = placeCard (spot, W, H); const int x = (int) card.getX() + 14, y = (int) card.getBottom() - 46; const bool c = ! run.step().conds.empty();
    prev.setBounds (x, y, 78, 34); prev.setEnabled (run.index() > 1); quit.setBounds (x + 84, y, 62, 34); show.setBounds (x + 152, y, 100, 34); show.setVisible (c); next.setBounds ((int) card.getRight() - 130, y, 116, 34);
    next.setButtonText (run.index() == run.count() - 1 ? pk ("TERMINAR", "FINISH") : pk ("SIGUIENTE", "NEXT")); repaint();
}
bool Coach::hitTest (int x, int y) { return y > 60 && ! (! spot.isEmpty() && ! card.contains ((float) x, (float) y) && spot.expanded (6).contains ((float) x, (float) y)); }
void Coach::paint (Graphics& g)
{
    if (! run.active()) return;
    spotlight (g, spot, card, 61);
    const int e = run.get()->engine; const bool c = ! run.step().conds.empty(); portrait (g, { card.getX() + 16, card.getY() + 16, 72, 92 }, e);
    Rectangle<float> b (card.getX() + 104, card.getY() + 14, card.getWidth() - 116, card.getHeight() - (c ? 88.0f : 62.0f)); bubble (g, b, { b.getX() - 9, b.getY() + 32 });
    bubbleText (&g, b.reduced (12, 9), run.title() + u8 (" · ") + pk ("PASO ", "STEP ") + String (run.index() + 1) + pk (" DE ", " OF ") + String (run.count()), run.step().title, run.step().text, 14.5f);
    if (c) { g.setFont (font (Face::c700, 13.5f, 0.03f)); g.setColour (ok ? Colour (0xff9be05a) : col::mustardHi); g.drawFittedText (ok && okAtEntry ? pk ("YA ESTÁ ASÍ EN TU SONIDO", "ALREADY LIKE THIS IN YOUR SOUND") : line, Rectangle<float> (card.getX() + 16, card.getBottom() - 72, card.getWidth() - 32, 20).toNearestInt(), Justification::centred, 1, 0.7f); }
    progress (g, { card.getX() + 14, card.getBottom() - 9, card.getWidth() - 28, 4 }, (float) (run.index() + 1) / (float) run.count());
}
void Coach::timerCallback()
{
    if (! run.active()) { stopTimer(); return; }
    bool o = false; const auto l = run.status (o); if (l != line || o != ok) { line = l; ok = o; repaint (card.toNearestInt()); }
    if (run.step().conds.empty() || ! ok) { wasOk = false; if (! ok) okAtEntry = false; return; }
    const auto now = Time::getMillisecondCounter(); if (! wasOk) { wasOk = true; okSince = now; }
    if (now - okSince > (okAtEntry ? 1300u : 1000u) && ! ModifierKeys::currentModifiers.isAnyMouseButtonDown()) run.go (1);
}
}
