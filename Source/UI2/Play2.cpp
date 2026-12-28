#include "Play2.h"
#include "../UI/Theme.h"
#include "../UI/DesignWidgets.h"
#include "../Core/SoundGenerator.h"
#include "../Help/I18n.h"

namespace flipper::v2
{
using namespace juce;
static String u8 (const char* s) { return String::fromUTF8 (s); }
static String pk (const char* a, const char* b) { return i18n::pick (a, b); }
static constexpr float cropX = 150, cropY = 215, cropW = 700, cropH = 1075;     // zona del arte original que se ve

//============================================================================== tablero
Rectangle<float> BoardMarks::zone (int e)
{
    const auto h = engines()[(size_t) e].hotspot;
    return { h.getX() + h.getWidth() * 0.12f, h.getY() + h.getHeight() * 0.05f, h.getWidth() * 0.76f, h.getHeight() * 0.8f };
}
int BoardMarks::at (Point<float> p) const
{
    int best = -1; float bd = 1;
    for (int e = 0; e < numEngines; ++e) { const auto z = zone (e); const float x = (p.x - z.getCentreX()) / (z.getWidth() * 0.5f), y = (p.y - z.getCentreY()) / (z.getHeight() * 0.5f), d = x * x + y * y; if (d < bd) { bd = d; best = e; } }
    return best;
}
void BoardMarks::hover (int e) { if (e == hov) return; if (hov >= 0) repaint (dirty (hov)); hov = e; if (hov >= 0) repaint (dirty (hov)); setMouseCursor (e >= 0 ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor); }
void BoardMarks::mouseMove (const MouseEvent& e) { hover (at (e.position)); }
void BoardMarks::setStates (int s, const std::array<bool, numEngines>& o)
{
    if (s != sel) { repaint (dirty (sel)); repaint (dirty (s)); sel = s; }
    for (int e = 0; e < numEngines; ++e) if (o[(size_t) e] != on[(size_t) e]) { on[(size_t) e] = o[(size_t) e]; repaint (dirty (e)); }
}
void BoardMarks::paint (Graphics& g)
{
    for (int e = 0; e < numEngines; ++e)
    {
        if (! g.getClipBounds().intersects (dirty (e))) continue;
        const auto z = zone (e);
        if (e == sel || e == hov)
        {
            const float a = e == sel ? 1.0f : 0.55f; const int n = e == sel ? 5 : 2;
            for (int i = n; i > 0; --i) { g.setColour (col::mustardHi.withAlpha (0.10f * a)); g.drawEllipse (z.expanded (2.0f + (float) i * 3.5f), 7.0f); }
            g.setColour (col::mustardHi.withAlpha (a)); g.drawEllipse (z.expanded (2), e == sel ? 4.6f : 3.0f);
        }
        Rectangle<float> l (z.getRight() - z.getWidth() * 0.04f - 21, jmax (cropY + 24.0f, z.getY() + z.getHeight() * 0.08f), 21, 21);   // lampara de encendido
        if (on[(size_t) e]) { g.setGradientFill (ColourGradient (Colour (0xccffb428), l.getCentreX(), l.getCentreY(), Colour (0x00ffb428), l.getCentreX() + 28, l.getCentreY(), true)); g.fillEllipse (l.expanded (18)); }
        g.setColour (Colours::black); g.fillEllipse (l.expanded (3));
        if (on[(size_t) e]) { g.setGradientFill (ColourGradient (Colour (0xfffff0a0), l.getCentreX(), l.getCentreY(), Colour (0xffa34d00), l.getRight(), l.getBottom(), true)); g.fillEllipse (l); }
        else { g.setColour (Colour (0xff2a0b08)); g.fillEllipse (l); }
    }
}

//============================================================================== canal de la mezcla
MixChannel::MixChannel (Context& c, int e) : engine (e), ctx (c), att (*c.proc.state.getParameter (ids::engineLevel (e)), [this] (float v) { lv = v; repaint(); if (ctx.onLevels) ctx.onLevels(); }, nullptr)
{ getProperties().set ("help", ids::engineLevel (e)); setMouseCursor (MouseCursor::PointingHandCursor); lv = c.proc.state.getParameter (ids::engineLevel (e))->getValue(); }

void MixChannel::paint (Graphics& g)
{
    const auto f = faceArea(); const float W = (float) getWidth();
    if (on) { g.setColour (Colour (0x30ffbe3c)); g.fillRoundedRectangle (f.expanded (4), 12); }
    g.setColour (on ? col::mustard : Colour (0xff3d2b18)); g.fillRoundedRectangle (f.expanded (3), 10); g.setColour (Colours::black); g.fillRoundedRectangle (f.expanded (2), 9);
    { Graphics::ScopedSaveState s (g); Path c; c.addRoundedRectangle (f, 8); g.reduceClipRegion (c); g.drawImage (faceImage (engine, ! on, realPx (g, 64)), f); }
    Rectangle<float> l (f.getRight() - 10, f.getY() - 4, 12, 12); g.setColour (Colours::black); g.fillEllipse (l.expanded (2)); if (on) { g.setColour (Colour (0x66ff3a1a)); g.fillEllipse (l.expanded (4)); } g.setColour (Colour (on ? 0xffe3391c : 0xff2a0b08)); g.fillEllipse (l); if (on) { g.setColour (Colour (0xffffb0a0)); g.fillEllipse (l.reduced (3.5f)); }
    g.setFont (font (Face::c700, 13, 0.03f)); g.setColour (on ? col::cream : col::dim); g.drawFittedText (engines()[(size_t) engine].technical, Rectangle<int> (0, 72, getWidth(), 16), Justification::centred, 1, 0.75f);
    if (on && role != Role::none) v2::text (g, LayerAnalysis::roleName (role), { 0, 86, W, 14 }, Face::c700, 11.5f, accentOf (engine), Justification::centred, 0.03f);
    auto box = [&] (Rectangle<float> r, const char* t, bool lit, Colour c) { g.setColour (lit ? c : Colour (0xff120c08)); g.fillRoundedRectangle (r, 4); g.setColour (lit ? c.brighter (0.3f) : (on ? Colour (0xff5b4a30) : col::line)); g.drawRoundedRectangle (r.reduced (0.5f), 4, 1); v2::text (g, t, r, Face::c700, 12.5f, lit ? col::ink : (on ? col::cream2 : Colour (0xff5b4a30)), Justification::centred, 0); };
    box (soloBox(), "S", solo && on, col::mustardHi); box (muteBox(), "M", mute && on, Colour (0xffff6a4a));

    const auto s = slot(); const float y = s.getBottom() - s.getHeight() * lv;
    g.setColour (Colours::black); g.fillRoundedRectangle (s.withSizeKeepingCentre (6, s.getHeight() + 6), 3);
    const bool act = on && heard;
    g.setColour (act ? col::mustard : Colour (0xff5b4a30)); g.fillRoundedRectangle (Rectangle<float> (s.getCentreX() - 1.5f, y, 3, s.getBottom() - y), 1.5f);
    Rectangle<float> cap (s.getCentreX() - 13, y - 7, 26, 14); g.setColour (Colours::black.withAlpha (0.8f)); g.fillRoundedRectangle (cap.translated (0, 2).expanded (1), 3);
    g.setGradientFill (ColourGradient::vertical (Colour (0xffece6d8), cap.getY(), Colour (0xff8f897c), cap.getBottom())); g.fillRoundedRectangle (cap, 3); g.setColour (Colour (0xff2a2118)); g.fillRect (cap.getX() + 3, cap.getCentreY() - 1, 20.0f, 2.0f);

    const auto m = meterArea(); g.setColour (Colours::black); g.fillRoundedRectangle (m, 2);
    if (meter > 0.01f)
    {
        ColourGradient gr (Colour (0xffe03a1e), 0, m.getY(), Colour (0xff57b04a), 0, m.getBottom(), false); gr.addColour (0.35, col::mustard); g.setGradientFill (gr);
        g.fillRect (m.reduced (1).withTop (m.getBottom() - 1 - (m.getHeight() - 2) * meter));
    }
    v2::text (g, String (roundToInt (lv * 100)) + "%", { 0, 162, W, 17 }, Face::c700, 14, act ? col::mustardHi : Colour (0xff6d5a3c), Justification::centred, 0.02f);
    // sonido de este motor: click para cambiarlo o guardarlo
    const auto q = pill(); g.setColour (Colour (0xff120c08)); g.fillRoundedRectangle (q, 4); g.setColour (on ? Colour (0xff6b4b24) : col::line); g.drawRoundedRectangle (q.reduced (0.5f), 4, 1);
    g.setFont (font (Face::c700, 11, 0.0f)); g.setColour (on ? col::cream : Colour (0xff6d5a3c)); g.drawFittedText (sound, q.withTrimmedLeft (4).withTrimmedRight (13).toNearestInt(), Justification::centredLeft, 1, 0.72f); g.setColour (on ? col::mustard : Colour (0xff5b4a30)); g.fillPath (arrow ({ q.getRight() - 11, q.getCentreY() - 2.5f, 7, 5 }, 2));
}
void MixChannel::setMeter (float t)
{
    const float n = t > meter ? t : jmax (t, meter - 0.09f);           // sube de una, baja suave
    if (std::abs (n - meter) < 0.008f && (n > 0.0f || meter == 0.0f)) return;
    meter = n; repaint (meterArea().expanded (1).getSmallestIntegerContainer());
}
void MixChannel::mouseDown (const MouseEvent& e)
{
    dragging = false; if (e.mods.isPopupMenu()) return;
    if (e.position.y >= 179) { if (onSounds) onSounds (engine); return; }
    if (on && (soloBox().expanded (2).contains (e.position) || muteBox().expanded (2).contains (e.position)))
    { if (e.position.y < 128.5f) ctx.proc.setSolo (engine, ! ctx.proc.isSolo (engine)); else ctx.proc.setMute (engine, ! ctx.proc.isMute (engine)); if (onSoloMute) onSoloMute(); return; }
    if (e.position.y < 90) { if (onFace) onFace (engine); return; }
    dragging = true; ctx.proc.pushHistory(); att.beginGesture();
    const auto s = slot(); const float y = s.getBottom() - s.getHeight() * lv;
    if (std::abs (e.position.y - y) > 9 && e.position.y < s.getBottom() + 6) att.setValueAsPartOfGesture (jlimit (0.0f, 1.0f, (s.getBottom() - e.position.y) / s.getHeight()));
    d0 = lv;
}
void MixChannel::mouseDrag (const MouseEvent& e) { if (dragging) att.setValueAsPartOfGesture (jlimit (0.0f, 1.0f, d0 - (float) e.getDistanceFromDragStartY() / (slot().getHeight() * (e.mods.isShiftDown() ? 6.0f : 1.0f)))); }
void MixChannel::mouseUp (const MouseEvent&) { if (dragging) att.endGesture(); dragging = false; }
void MixChannel::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) { att.setValueAsCompleteGesture (jlimit (0.0f, 1.0f, lv + jlimit (-0.05f, 0.05f, w.deltaY * 0.1f))); }
void MixChannel::mouseDoubleClick (const MouseEvent& e) { if (! e.mods.isPopupMenu() && e.position.y >= 90 && e.position.y < 179 && e.position.x > 26) att.setValueAsCompleteGesture (ctx.proc.state.getParameter (ids::engineLevel (engine))->getDefaultValue()); }

//============================================================================== franja HIBRIDO
void PlayScreen::Hybrid::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat(); inset (g, b, 6);
    auto nm = [] (int e) { return u8 (engines()[(size_t) e].character); };
    v2::text (g, pk ("HÍBRIDO", "HYBRID"), { 12, 0, 70, b.getHeight() }, Face::bebas, 17, parts.size() > 1 ? col::mustard : col::faint, Justification::centredLeft, 0.05f);
    const float cross = b.getRight() - 236;
    if (parts.size() < 2) v2::text (g, parts.empty() ? pk ("NINGÚN MOTOR ENCENDIDO", "NO ENGINE IS ON") : nm (parts[0].first) + pk (" SOLO · ENCENDÉ OTRO MOTOR PARA MEZCLAR", " ALONE · TURN ON ANOTHER ENGINE TO BLEND"), { 84, 0, cross - 94, b.getHeight() }, Face::c600, 12.5f, col::soft, Justification::centredLeft, 0.03f);
    else if (parts.size() == 2)
    {
        const auto &p = parts[0], &q = parts[1]; const float lw = textW (nm (p.first), Face::c700, 14) + 6, rw = textW (nm (q.first), Face::c700, 14) + 6; const int a = roundToInt (p.second * 100);
        v2::text (g, nm (p.first), { 84, 0, lw, b.getHeight() }, Face::c700, 14, accentOf (p.first), Justification::centredLeft);
        v2::text (g, nm (q.first), { cross - 14 - rw, 0, rw, b.getHeight() }, Face::c700, 14, accentOf (q.first), Justification::centredRight);
        Rectangle<float> bar (84 + lw + 36, b.getCentreY() - 6, cross - 14 - rw - 36 - (84 + lw + 36), 12); g.setColour (Colours::black); g.fillRoundedRectangle (bar.expanded (1), 6);
        v2::text (g, String (a), { bar.getX() - 32, 0, 26, b.getHeight() }, Face::c700, 15, col::mustardHi, Justification::centredRight, 0); v2::text (g, String (100 - a), { bar.getRight() + 6, 0, 26, b.getHeight() }, Face::c700, 15, col::mustardHi, Justification::centredLeft, 0);
        const float m = bar.getX() + bar.getWidth() * p.second; g.setColour (accentOf (p.first)); g.fillRoundedRectangle (bar.withRight (m - 1), 5); g.setColour (accentOf (q.first)); g.fillRoundedRectangle (bar.withLeft (m + 1), 5);
    }
    else
    {
        Rectangle<float> bar (84, 5, cross - 98, b.getHeight() - 10); float x = bar.getX();
        for (auto& p : parts)
        {
            Rectangle<float> r (x, bar.getY(), bar.getWidth() * p.second - 2, bar.getHeight()); x += bar.getWidth() * p.second; if (r.getWidth() < 3) continue;
            g.setColour (accentOf (p.first)); g.fillRoundedRectangle (r, 3); g.setColour (col::ink); g.setFont (font (Face::c700, 12, 0.02f)); const String n (roundToInt (p.second * 100));
            if (r.getWidth() > 24) g.drawFittedText (r.getWidth() > 74 ? nm (p.first) + " " + n : n, r.reduced (3, 0).toNearestInt(), Justification::centred, 1, 0.65f);
        }
    }
    g.setColour (Colour (0x40c89a4c)); g.fillRect (cross, 6.0f, 1.0f, b.getHeight() - 12);
    v2::text (g, pk ("MODULACIÓN CRUZADA", "CROSS MODULATION"), { cross + 12, 0, 130, b.getHeight() }, Face::c600, 12, col::faint, Justification::centredLeft, 0.03f);
    Rectangle<float> tg (b.getRight() - 94, b.getCentreY() - 8, 84, 16); g.setColour (col::orange.withAlpha (0.55f)); const float d[] = { 3, 2 }; Path o, dash; o.addRoundedRectangle (tg, 3); PathStrokeType (1).createDashedStroke (dash, o, d, 2); g.fillPath (dash);
    v2::text (g, pk ("PRÓXIMAMENTE", "COMING SOON"), tg, Face::c700, 10.5f, col::orange.withAlpha (0.8f));
}

//============================================================================== pantalla JUGAR
PlayScreen::PlayScreen (Context& c) : ctx (c), marks (c), teacher ("", Btn::Look::small), gen (i18n::tr ("GENERAR"), Btn::Look::bigLit), vari (i18n::tr ("VARIACIONES"), Btn::Look::big), fav (i18n::tr ("FAVORITO"), Btn::Look::big), learn ("MACRO LEARN", Btn::Look::small), clean (pk ("SONIDO LIMPIO", "CLEAN SOUND"), Btn::Look::small)
{
    setBounds (0, 0, 1280, 800); setInterceptsMouseClicks (false, true);
    clip.setBounds (boardArea()); clip.setInterceptsMouseClicks (false, true); addAndMakeVisible (clip);
    space.setInterceptsMouseClicks (false, true); space.setBounds (0, 0, 1024, 1536); clip.addAndMakeVisible (space);
    space.setTransform (AffineTransform::translation (-cropX, -cropY).scaled (466 / cropW, 716 / cropH));
    marks.setBounds (0, 0, 1024, 1536); anim.setBounds (0, 0, 1024, 1536); space.addAndMakeVisible (anim); space.addAndMakeVisible (marks);
    anim.setFrameRates (30, 10); anim.setVisibleArea ({ (int) cropX, (int) cropY, (int) cropW, (int) cropH }); anim.onSfx = [this] (anim::Sfx s, int e) { ctx.proc.sfx.trigger ((int) s, e); };
    anim.setEnabled ((bool) ctx.proc.state.state.getProperty (ids::animOn, true)); ctx.proc.sfx.enabled.store ((bool) ctx.proc.state.state.getProperty (ids::sfxOn, false));
    marks.onPick = [this] (int e) { if (e < 0) return; if (onEngine) onEngine (e); anim.trigger (e); }; marks.onToggle = [this] (int e) { if (e >= 0) toggle (e); };

    // PERSONAJE / CHARACTER
    teacher.px = 14; teacher.setBounds (644, 258, 166, 38); teacher.getProperties().set ("help", "ui:teacher"); teacher.onClick = [this] { if (onTeacher) onTeacher(); }; addAndMakeVisible (teacher);
    { KnobStyle s; s.size = 116; s.gold = true; s.showLabel = false; s.showValue = false; s.label = "CHARACTER"; auto k = std::make_unique<Knob> (ctx, ids::character, s); k->place (931, 106); addAndMakeVisible (*k);
      auto* kp = k.get(); k->onChange = [this, kp] { charName.set (i18n::tr (characterDescriptor (kp->value()))); }; charName.f = Face::bebas; charName.px = 34; charName.c = col::mustardHi; charName.setBounds (840, 234, 182, 36); addAndMakeVisible (charName); k->onChange(); knobs.push_back (std::move (k)); }

    // GENERAR
    gen.px = 34; gen.setBounds (1052, 100, 198, 86); vari.px = 21; vari.setBounds (1052, 196, 198, 46); fav.px = 21; fav.setBounds (1052, 250, 198, 46);
    gen.getProperties().set ("help", "ui:generate"); vari.getProperties().set ("help", "ui:variations"); fav.getProperties().set ("help", "ui:favorite");
    gen.onClick = [this] { auto t = [this] { return pk ("Semilla ", "Seed ") + String (ctx.proc.lastSeed()); }; ctx.act ('G', i18n::tr ("GENERADO"), [this, t] { ctx.proc.generateSound(); ctx.proc.state.state.setProperty (presetName, t(), nullptr); }, t); }; vari.onClick = [this] { variations(); }; fav.onClick = [this] { saveFavorite(); };
    gen.onMenu = [this] { generateMenu(); };
    for (auto* b : { &gen, &vari, &fav }) addAndMakeVisible (*b);

    // MEZCLA
    hybrid.setInterceptsMouseClicks (false, false); hybrid.setBounds (508, 336, 742, 28); addAndMakeVisible (hybrid);
    for (int e = 0; e < numEngines; ++e) { auto& m = mix[(size_t) e]; m = std::make_unique<MixChannel> (ctx, e); m->setBounds (508 + e * 83, 374, 82, 202); m->onFace = [this] (int i) { toggle (i); }; m->onSoloMute = [this] { soloMute(); }; m->onSounds = [this] (int i) { soundMenu (i); }; addAndMakeVisible (*m); }

    // MACROS
    const auto& mi = flipper::macros();
    for (int i = 0; i < 8; ++i)
    {
        KnobStyle s; s.size = 80; s.gold = true; s.accent = col::mustard; s.label = i18n::tr (u8 (mi[(size_t) i].label)); s.labelPx = 15; s.valuePx = 17; s.macro = i;
        const float x = 553.0f + (float) i * 93; auto k = std::make_unique<Knob> (ctx, ids::macro (i), s); k->place (x, 632); addAndMakeVisible (*k); knobs.push_back (std::move (k));
        assigns[(size_t) i].setBounds ((int) x - 45, 760, 90, 15); addAndMakeVisible (assigns[(size_t) i]);
    }
    // ON/OFF de los seis procesamientos generales y escucha sin ninguno
    auto sw = [this] (int fx, Knob& k, int x, int y) { auto s = std::make_unique<FxSwitch> (ctx, fx, k); s->setBounds (x, y, 38, 18); addAndMakeVisible (*s); switches.push_back (std::move (s)); };
    sw (0, *knobs[0], 980, 104); const int macroOf[] = { 0, 3, 2, 4, 5 }; for (int i = 0; i < 5; ++i) sw (i + 1, *knobs[(size_t) macroOf[i] + 1], 553 + macroOf[i] * 93 + 11, 626);
    clean.setBounds (976, 598, 134, 27); clean.px = 13; clean.getProperties().set ("help", ids::fxBypass); addAndMakeVisible (clean);
    cleanAtt = std::make_unique<ParameterAttachment> (*ctx.proc.state.getParameter (ids::fxBypass), [this] (float v) { clean.lit = v > 0.5f; clean.repaint(); }, nullptr); cleanAtt->sendInitialUpdate();
    clean.onClick = [this] { cleanAtt->setValueAsCompleteGesture (clean.lit ? 0.0f : 1.0f); };
    ctx.proc.addListener (this); addChildComponent (saver); saver.onSave = [this] (int e, String n) { saveSound (e, n); };
    learn.setBounds (1120, 598, 124, 27); learn.px = 13; learn.getProperties().set ("help", "ui:mod_source"); learn.onClick = [this] { ctx.setLearn (1); }; addAndMakeVisible (learn);
    setEngine (0); routesChanged();
}

void PlayScreen::setEngine (int e) { engine = e; anim.setIdleEngine (e); teacher.setButtonText (pk ("PREGUNTALE A ", "ASK ") + u8 (engines()[(size_t) e].character)); teacher.px = jmin (14.0f, 14.0f * 146.0f / textW (teacher.getButtonText(), Face::c700, 14, 0.06f)); knobs[0]->style.accent = accentOf (e); knobs[0]->repaint(); engineStates(); if (onStaticChanged) onStaticChanged(); }

void PlayScreen::toggle (int e)
{
    auto* p = ctx.proc.state.getParameter (ids::engineOn (e)); ctx.proc.pushHistory();
    p->beginChangeGesture(); p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f); p->endChangeGesture();
    if (onEngine) onEngine (e); engineStates();
}

void PlayScreen::engineStates()
{
    std::array<bool, numEngines> on {}; std::vector<std::pair<int, float>> parts; float tot = 0;
    for (int e = 0; e < numEngines; ++e)
    {
        on[(size_t) e] = ctx.proc.state.getParameter (ids::engineOn (e))->getValue() > 0.5f; if (mix[(size_t) e]) mix[(size_t) e]->setOn (on[(size_t) e]);
        if (on[(size_t) e]) { const float l = ctx.proc.state.getParameter (ids::engineLevel (e))->getValue(); parts.push_back ({ e, l }); tot += l; }
    }
    for (auto& p : parts) p.second = tot > 0.001f ? p.second / tot : 1.0f / (float) parts.size();
    if (parts != hybrid.parts) { hybrid.parts = parts; hybrid.repaint(); }
    marks.setStates (engine, on); soloMute(); nameSounds();
    if (wasOn != on[(size_t) engine]) { wasOn = on[(size_t) engine]; if (onStaticChanged) onStaticChanged(); }
}

void PlayScreen::soloMute()
{
    bool any = false; auto isOn = [this] (int e) { return ctx.proc.state.getParameter (ids::engineOn (e))->getValue() > 0.5f; };
    for (int e = 0; e < numEngines; ++e) any |= isOn (e) && ctx.proc.isSolo (e);
    for (int e = 0; e < numEngines; ++e) if (mix[(size_t) e]) mix[(size_t) e]->setHeard (ctx.proc.isSolo (e), ctx.proc.isMute (e), ! ctx.proc.isMute (e) && (! any || ctx.proc.isSolo (e)));
}

//============================================================================== un sonido por motor
void PlayScreen::nameSounds()
{
    std::map<String, float> now; for (auto& kv : SoundGenerator::capture (ctx.proc.state)) now[kv.first] = kv.second;
    for (int e = 0; e < numEngines; ++e)
    {
        auto& s = sounds[(size_t) e]; const bool on = now[ids::engineOn (e)] > 0.5f; s = on ? pk ("PROPIO", "CUSTOM") : pk ("ELEGIR", "PICK");
        if (on) for (auto& p : ctx.proc.presets.all()) if (PresetManager::singleEngine (p) == e && SoundGenerator::sameEngine (now, p.values, e)) { s = p.name.toUpperCase(); if (p.name == ctx.proc.state.state.getProperty (presetName).toString()) break; }
        if (on && s == pk ("PROPIO", "CUSTOM")) for (auto& p : ctx.proc.presets.all()) if (p.engineOn[(size_t) e] && SoundGenerator::sameEngine (now, p.values, e)) { s = p.name.toUpperCase(); break; }   // viene de un hibrido guardado
        if (mix[(size_t) e]) mix[(size_t) e]->setSound (s);
    }
}
void PlayScreen::soundMenu (int e)
{
    PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); const auto& all = ctx.proc.presets.all(); const String who = u8 (engines()[(size_t) e].character);
    m.addSectionHeader (pk ("SONIDO DE ", "SOUND OF ") + who + pk (" · EL RESTO NO CAMBIA", " · THE REST STAYS")); PopupMenu mine; std::map<char, PopupMenu> fam;
    for (int i = 0; i < (int) all.size(); ++i) { const auto& p = all[(size_t) i]; if (PresetManager::singleEngine (p) != e) continue; const bool sel = p.name.toUpperCase() == sounds[(size_t) e]; if (! p.factory) mine.addItem (i + 100, p.name, true, sel); else fam[p.family].addItem (i + 100, p.name, true, sel); }
    m.addSubMenu (pk ("MIS SONIDOS DE ", "MY SOUNDS OF ") + who, mine, mine.getNumItems() > 0); m.addSeparator();
    for (const char* f = PresetManager::families; *f != 0; ++f) if (fam.count (*f)) m.addSubMenu (PresetManager::familyName (*f), fam[*f]);
    m.addSeparator(); m.addItem (1, pk ("GUARDAR ESTE SONIDO DE ", "SAVE THIS SOUND OF ") + who + "...", ctx.proc.state.getParameter (ids::engineOn (e))->getValue() > 0.5f);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (mix[(size_t) e].get()).withTargetScreenArea (mix[(size_t) e]->localAreaToGlobal (MixChannel::pill().toNearestInt())), [z = SafePointer<PlayScreen> (this), e] (int r) { if (z == nullptr || r == 0) return; if (r == 1) { z->askName (e); return; } const auto& a = z->ctx.proc.presets.all(); if (r - 100 < (int) a.size()) { const auto p = a[(size_t) r - 100]; z->putSound (e, p); } });
}
void PlayScreen::putSound (int e, const PresetManager::Preset& p)
{
    int others = 0; for (int k = 0; k < numEngines; ++k) others += k != e && ctx.proc.state.getParameter (ids::engineOn (k))->getValue() > 0.5f;
    ctx.act ('P', u8 (engines()[(size_t) e].character), [this, e, &p] { ctx.proc.applyWithHistory (SoundGenerator::withEngine (SoundGenerator::capture (ctx.proc.state), p.values, e)); }, [&p] { return p.name; }, others > 0 ? pk ("Mi mezcla", "My blend") : p.name);
    if (onEngine) onEngine (e); engineStates(); if (ctx.audition) ctx.audition();
}
void PlayScreen::saveSound (int e, const String& name)
{
    const auto s = SoundGenerator::onlyEngine (SoundGenerator::capture (ctx.proc.state), e);
    if (ctx.proc.presets.save (name, PresetManager::categoryFor (s), {}, false, s).existsAsFile()) { ctx.proc.presets.rescan(); nameSounds(); if (onSoundChanged) onSoundChanged(); }
}
PlayScreen::SaveBox::SaveBox() : ok (i18n::tr ("GUARDAR"), Btn::Look::small), no (pk ("CANCELAR", "CANCEL"), Btn::Look::small)
{
    setBounds (654, 392, 450, 132); name.setBounds (18, 44, 414, 34); name.setFont (font (Face::c600, 16, 0.02f)); name.setIndents (9, 0); name.setJustification (Justification::centredLeft); no.setBounds (208, 88, 108, 32); ok.setBounds (324, 88, 108, 32); ok.lit = true;
    for (Component* c : std::initializer_list<Component*> { &name, &ok, &no }) addAndMakeVisible (c);
    no.onClick = [this] { setVisible (false); }; name.onEscapeKey = no.onClick; ok.onClick = [this] { const auto n = name.getText().trim(); if (n.isEmpty()) return; setVisible (false); if (onSave) onSave (engine, n); }; name.onReturnKey = ok.onClick;
}
void PlayScreen::SaveBox::ask (int e, const String& hint) { engine = e; name.setText (hint, false); name.setTextToShowWhenEmpty (pk ("NOMBRE DEL SONIDO", "SOUND NAME"), col::dim); setVisible (true); toFront (false); if (isShowing()) name.grabKeyboardFocus(); repaint(); }
void PlayScreen::SaveBox::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat(); g.setColour (Colour (0xff1c120b)); g.fillRoundedRectangle (b, 8); g.setColour (accentOf (engine)); g.drawRoundedRectangle (b.reduced (1), 8, 2);
    v2::text (g, pk ("GUARDAR SOLO EL SONIDO DE ", "SAVE ONLY THE SOUND OF ") + u8 (engines()[(size_t) engine].character), { 18, 12, 414, 24 }, Face::bebas, 21, col::mustardHi, Justification::centredLeft, 0.03f);
}

void PlayScreen::measureRoles()
{
    const auto now = SoundGenerator::capture (ctx.proc.state); std::vector<int> on; for (int e = 0; e < numEngines; ++e) if (ctx.proc.state.getParameter (ids::engineOn (e))->getValue() > 0.5f) on.push_back (e);
    auto show = [this] { for (int e = 0; e < numEngines; ++e) if (mix[(size_t) e]) mix[(size_t) e]->setRole (ctx.roles[(size_t) e]); };
    if (on.size() < 2) { ctx.roles.fill (Role::none); measured.clear(); show(); return; }
    // un hibrido de fabrica ya sabe para que puso a cada motor
    const auto name = ctx.proc.state.state.getProperty (presetName).toString();
    for (auto& p : ctx.proc.presets.all()) if (p.roles.length() == (int) on.size() && p.name == name) { bool same = true; for (int e = 0; e < numEngines; ++e) same &= p.engineOn[(size_t) e] == (std::find (on.begin(), on.end(), e) != on.end()); if (same) { ctx.roles.fill (Role::none); for (size_t i = 0; i < on.size(); ++i) ctx.roles[(size_t) on[i]] = (Role) (char) p.roles[(int) i]; measured.clear(); show(); return; } }
    if (! measured.empty() && SoundGenerator::equal (measured, now)) return;
    measured = now; if (probe == nullptr) probe = std::make_unique<SoundProbe>();
    float low = 0; for (auto& p : ctx.proc.presets.all()) if (p.name == name) low = p.family == 'B' ? 1.0f : 0.0f;
    probe->layers (now, low > 0.5f ? 36 : 48, [z = SafePointer<PlayScreen> (this), show] (std::vector<Layer> l) { if (z == nullptr) return; z->ctx.roles.fill (Role::none); if (l.size() > 1) for (auto& q : l) z->ctx.roles[(size_t) q.engine] = q.role; show(); });
}

void PlayScreen::routesChanged()
{
    StringArray n[8]; for (auto& r : ctx.proc.mod->routes()) if (ModMatrix::isMacro (r.source)) n[r.source - ModMatrix::macro1].add (ctx.nameOf (r.param));
    const char* es[] = { "graves y peso", "corte de todos", "vibración interna", "ruido y grano", "estéreo", "reverb global", "ataque de todos", "liberación de todos" };
    const char* en[] = { "lows and weight", "every cutoff", "inner motion", "noise and grit", "stereo", "global reverb", "every attack", "every release" };
    for (int i = 0; i < 8; ++i) assigns[(size_t) i].set (n[i].isEmpty() ? pk (es[i], en[i]) : "+ " + n[i].joinIntoString (", "));
}

void PlayScreen::visibilityChanged() { anim.setVisible (isVisible()); if (isVisible()) { dirty.store (true); soloMute(); startTimerHz (12); } else stopTimer(); }
void PlayScreen::timerCallback()
{
    if (! isVisible()) { stopTimer(); return; }
    if (dirty.exchange (false)) quiet = 6; else if (quiet > 0 && --quiet == 0) { nameSounds(); measureRoles(); }       // recien cuando dejas de mover cosas
    for (int e = 0; e < numEngines; ++e)
    {
        const float p = ctx.proc.engineMeter (e);                    // -48 a 0 dB
        mix[(size_t) e]->setMeter (ctx.proc.getHeldNotes() == 0 && p < 0.004f ? 0.0f : jlimit (0.0f, 1.0f, 1.0f + Decibels::gainToDecibels (p, -60.0f) / 48.0f));
    }
}

void PlayScreen::variations()
{
    const auto base = (uint32) Random::getSystemRandom().nextInt (999990) + 1; auto v = std::make_shared<std::array<Snapshot, 4>>();
    for (int i = 0; i < 4; ++i) (*v)[(size_t) i] = ctx.proc.variation (base + (uint32) i);
    PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); m.addSectionHeader (i18n::tr ("VARIACIONES")); for (int i = 0; i < 4; ++i) m.addItem (i + 1, i18n::tr (u8 ("VARIACIÓN")) + " " + String (i + 1));
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&vari), [safe = SafePointer<PlayScreen> (this), v] (int r) { if (safe && r > 0) safe->ctx.act ('V', i18n::tr (u8 ("VARIACIÓN")), [safe, v, r] { safe->ctx.proc.applyWithHistory ((*v)[(size_t) r - 1]); }, [r] { return String (r) + pk (" de 4", " of 4"); }); });
}
void PlayScreen::generateMenu()
{
    auto& p = ctx.proc; PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); m.addSectionHeader (i18n::tr ("GENERADO") + (p.generatedCount() > 0 ? "  (" + String (p.generatedIndex() + 1) + " / " + String (p.generatedCount()) + ")" : String()));
    m.addItem (1, pk ("SONIDO GENERADO ANTERIOR", "PREVIOUS GENERATED SOUND"), p.generatedIndex() > 0); m.addItem (2, pk ("SONIDO GENERADO SIGUIENTE", "NEXT GENERATED SOUND"), p.generatedIndex() < p.generatedCount() - 1);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&gen), [safe = SafePointer<PlayScreen> (this)] (int r) { if (! safe || r == 0) return; safe->ctx.act ('G', i18n::tr ("GENERADO"), [safe, r] { if (r == 1) safe->ctx.proc.previousGenerated(); else safe->ctx.proc.nextGenerated(); }); });
}
void PlayScreen::saveFavorite()
{
    const auto s = SoundGenerator::capture (ctx.proc.state); const String name = u8 (engines()[(size_t) engine].character) + " " + Time::getCurrentTime().formatted ("%d-%m %H.%M");
    if (ctx.proc.presets.save (name, PresetManager::categoryFor (s), "favorito", true, s, ctx.rolesText(), {}).existsAsFile()) { ctx.proc.presets.rescan(); ctx.syncTimeline(); ctx.proc.state.state.setProperty (presetName, name, nullptr); if (onSoundChanged) onSoundChanged(); }
}

void PlayScreen::drawStatic (Graphics& g)
{
    // tablero original
    const auto pf = boardArea().toFloat(); g.setColour (Colour (0xff7a5528)); g.fillRoundedRectangle (pf.expanded (6), 14); g.setColour (Colour (0xff3d2b18)); g.fillRoundedRectangle (pf.expanded (5), 13); g.setColour (Colours::black); g.fillRoundedRectangle (pf.expanded (2), 11);
    {
        Graphics::ScopedSaveState s (g); Path c; c.addRoundedRectangle (pf, 10); g.reduceClipRegion (c);
        g.drawImage (shrink (theme::image ("main_playfield_jpg").getClippedImage ({ (int) cropX, (int) cropY, (int) cropW, (int) cropH }), realPx (g, 466), realPx (g, 716)), pf);
        const Colour k (0xcc000000), z (0x00000000);
        g.setGradientFill (ColourGradient (k, pf.getX(), 0, z, pf.getX() + 38, 0, false)); g.fillRect (pf.withWidth (38)); g.setGradientFill (ColourGradient (k, pf.getRight(), 0, z, pf.getRight() - 38, 0, false)); g.fillRect (pf.withLeft (pf.getRight() - 38));
        g.setGradientFill (ColourGradient::vertical (k, pf.getY(), z, pf.getY() + 38)); g.fillRect (pf.withHeight (38)); g.setGradientFill (ColourGradient::vertical (z, pf.getBottom() - 54, k, pf.getBottom())); g.fillRect (pf.withTop (pf.getBottom() - 54));
    }
    v2::text (g, pk ("CLICK = ELEGIR PERSONAJE", "CLICK = PICK A CHARACTER"), { 28, 758, 220, 18 }, Face::c700, 12, col::cream, Justification::centredLeft, 0.06f);
    v2::text (g, pk ("DOBLE CLICK = ENCENDER", "DOUBLE CLICK = TURN ON"), { 250, 758, 220, 18 }, Face::c700, 12, col::cream, Justification::centredRight, 0.06f);

    // PERSONAJE
    module (g, { 494, 78, 330, 232 }, i18n::tr ("PERSONAJE"));
    const auto& in = engines()[(size_t) engine]; const auto acc = accentOf (engine); Rectangle<float> po (510, 106, 120, 188);
    g.setColour (Colours::black); g.fillRoundedRectangle (po.expanded (5), 12); g.setColour (Colour (0xffa87a2e)); g.fillRoundedRectangle (po.expanded (4), 11); g.setColour (Colours::black); g.fillRoundedRectangle (po.expanded (2), 9);
    {
        auto src = theme::image (in.portrait); const float ar = po.getWidth() / po.getHeight(); const int w = jmin (src.getWidth(), roundToInt ((float) src.getHeight() * ar)), h = jmin (src.getHeight(), roundToInt ((float) w / ar));
        Graphics::ScopedSaveState s (g); Path c; c.addRoundedRectangle (po, 8); g.reduceClipRegion (c); g.drawImage (shrink (src.getClippedImage ({ (src.getWidth() - w) / 2, 0, w, h }), realPx (g, po.getWidth()), realPx (g, po.getHeight())), po);
    }
    const String name = u8 (in.character); StringArray ln; if (textW (name, Face::bebas, 46, 0.03f) <= 168) ln.add (name); else { const auto w = StringArray::fromTokens (name, " ", ""); if (w.size() < 2) ln.add (name); else for (int i = 0; i < w.size(); ++i) { if (! ln.isEmpty() && textW (ln[ln.size() - 1] + " " + w[i], Face::bebas, 40, 0.03f) <= 168) ln.set (ln.size() - 1, ln[ln.size() - 1] + " " + w[i]); else ln.add (w[i]); } }
    float px = ln.size() == 1 ? 46.0f : 40.0f; for (auto& l : ln) px = jmin (px, px * 168.0f / jmax (168.0f, textW (l, Face::bebas, px, 0.03f)));
    float y = 104; for (auto& l : ln) { v2::text (g, l, { 644, y + 2, 176, px }, Face::bebas, px, Colours::black, Justification::centredLeft, 0.03f); v2::text (g, l, { 644, y, 176, px }, Face::bebas, px, acc, Justification::centredLeft, 0.03f); y += px * 0.92f; }
    y = jmax (y + 6, 160.0f); v2::text (g, i18n::tr ("MOTOR") + " " + in.technical, { 644, y, 170, 18 }, Face::c700, 15, col::cream, Justification::centredLeft, 0.04f);
    g.setFont (font (Face::c600, 13, 0.03f)); g.setColour (col::cream2); g.drawFittedText (i18n::tr (u8 (identityFor (engine).subtitle)), Rectangle<int> (644, (int) y + 19, 168, 32), Justification::topLeft, 2, 0.85f);
    const bool on = ctx.proc.state.getParameter (ids::engineOn (engine))->getValue() > 0.5f; g.setColour (Colour (on ? 0xffff5a3a : 0xff4a2a20)); g.fillEllipse (645, 239, 9, 9); v2::text (g, i18n::tr (on ? "ENCENDIDO" : "APAGADO"), { 660, 234, 120, 18 }, Face::c700, 14, on ? Colour (0xffff7a5a) : col::dim, Justification::centredLeft);

    module (g, { 836, 78, 190, 232 }, "CHARACTER"); v2::text (g, pk ("LIMPIO · CÁLIDO · SUCIO · ROTO", "CLEAN · WARM · DIRTY · BROKEN"), { 838, 276, 186, 16 }, Face::c600, 12, col::soft, Justification::centred, 0.03f);
    module (g, { 1038, 78, 226, 232 }, pk ("GENERADOR", "GENERATOR"));
    module (g, { 494, 324, 770, 256 }, pk ("MEZCLA DE MOTORES", "ENGINE MIX"));
    module (g, { 494, 594, 770, 190 }, "MACROS");
    v2::text (g, pk ("8 MACROS PARA TODO EL SONIDO", "8 MACROS FOR THE WHOLE SOUND"), { 726, 606, 240, 18 }, Face::c600, 12, col::dim, Justification::centredRight, 0.05f);
}
}
