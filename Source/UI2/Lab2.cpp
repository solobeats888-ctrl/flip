#include "Lab2.h"
#include "../Help/I18n.h"
#include "../UI/Theme.h"

namespace flipper::v2
{
using namespace juce;
using Gen = SoundGenerator;
static String u8 (const char* s) { return String::fromUTF8 (s); }
static String pk (const char* a, const char* b) { return i18n::pick (a, b); }
static const Colour blueB { 0xff3fa9f5 }, darkInset { 0xff0f0a07 };
static const char* groupIds[] = { "osc", "filter", "env", "mod" };

//============================================================================== piezas
void LabScreen::Pill::paintButton (Graphics& g, bool over, bool)
{
    auto b = getLocalBounds().toFloat().reduced (0.5f); const bool on = getToggleState();
    if (kind == Kind::face)
    {
        if (on) { g.setColour (Colour (0x40ffbe3c)); g.fillRoundedRectangle (b, 8); }
        auto f = b.reduced (3); g.setColour (on ? col::mustard : (over ? Colour (0xff6b4b24) : col::line)); g.fillRoundedRectangle (f.expanded (2), 7);
        Graphics::ScopedSaveState s (g); Path c; c.addRoundedRectangle (f, 5); g.reduceClipRegion (c); g.drawImage (faceImage (faceOf, false, realPx (g, f.getWidth())), f); return;
    }
    const float r = kind == Kind::chip ? b.getHeight() * 0.5f : (kind == Kind::seg ? 0.0f : 5.0f);
    if (on && kind != Kind::lock) g.setGradientFill (ColourGradient::vertical (Colour (0xffffd96e), 0, Colour (0xffe6a523), b.getBottom()));
    else g.setColour (Colour (on ? 0xff2f2113 : 0xff120c08));
    g.fillRoundedRectangle (b, r); g.setColour (on ? col::mustard : (over ? Colour (0xff6b4b24) : col::line)); g.drawRoundedRectangle (b, r, on && kind == Kind::lock ? 1.6f : 1.0f);
    const Colour c = on ? (kind == Kind::lock ? col::mustardHi : col::ink) : (over ? col::cream : col::cream2);
    if (kind != Kind::lock) { v2::text (g, getButtonText(), b, kind == Kind::seg ? Face::bebas : Face::c700, kind == Kind::seg ? 20.0f : 12.5f, c, Justification::centred, 0.04f); return; }
    float x = 8;
    if (faceOf >= 0) { g.drawImage (faceImage (faceOf, ! on, realPx (g, 20)), { x, b.getCentreY() - 10, 20, 20 }); x += 26; if (on) { g.setColour (c); g.fillPath (padlock ({ b.getRight() - 17, b.getCentreY() - 6, 9, 11 })); } }
    else { const float w = textW (getButtonText(), Face::c700, 12.5f, 0.04f) + 17; x = getWidth() < 100 ? (b.getWidth() - w) * 0.5f : x + 2; g.setColour (c); g.fillPath (padlock ({ x, b.getCentreY() - 6, 10, 12 })); x += 16; }
    g.setFont (font (Face::c700, 12.5f, 0.04f)); g.setColour (c); g.drawFittedText (getButtonText(), Rectangle<float> (x, 0, b.getWidth() - x - (faceOf >= 0 ? 18 : 2), b.getHeight()).toNearestInt(), Justification::centredLeft, 1, 0.75f);
}
void LabScreen::Slide::set (const MouseEvent& e) { if (e.mods.isPopupMenu()) return; v = jlimit (0.05f, 1.0f, (e.position.x - 8) / ((float) getWidth() - 58)); repaint(); if (onMove) onMove (v); }
void LabScreen::Slide::paint (Graphics& g)
{
    v2::text (g, String (roundToInt (v * 100)) + "%", { (float) getWidth() - 40, 0, 40, (float) getHeight() }, Face::c700, 14.5f, col::mustardHi, Justification::centredRight, 0);
    Rectangle<float> t (8, (float) getHeight() * 0.5f - 4, (float) getWidth() - 58, 8); g.setColour (Colours::black); g.fillRoundedRectangle (t.expanded (1), 5); g.setColour (col::mustard); g.fillRoundedRectangle (t.withWidth (t.getWidth() * v), 4);
    Rectangle<float> k = Rectangle<float> (15, 19).withCentre ({ t.getX() + t.getWidth() * v, t.getCentreY() }); g.setColour (Colours::black); g.fillRoundedRectangle (k.translated (0, 2), 3); g.setGradientFill (ColourGradient::vertical (Colour (0xffefe9dc), k.getY(), Colour (0xff9a9488), k.getBottom())); g.fillRoundedRectangle (k, 3);
}
void LabScreen::Snap::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (0.5f);
    if (sel) g.setGradientFill (ColourGradient::vertical (Colour (0xffffd96e), 0, Colour (0xffe6a523), b.getBottom())); else g.setColour (Colour (full ? 0xff1d140d : 0xff0d0906)); g.fillRoundedRectangle (b, 5);
    if (full || sel) { g.setColour (sel ? Colours::black : Colour (0xff4a3520)); g.drawRoundedRectangle (b, 5, 1); } else { const float d[] = { 4, 3 }; Path p, q; p.addRoundedRectangle (b, 5); PathStrokeType (1).createDashedStroke (q, p, d, 2); g.setColour (Colour (0xff5b4a30)); g.fillPath (q); }
    const auto c = sel ? col::ink : (full ? col::cream : col::dim); v2::text (g, String::charToString ((juce_wchar) ('A' + i)), { 6, 0, 22, b.getHeight() }, Face::bebas, 24, c, Justification::centred, 0);
    g.setFont (font (Face::c700, 12, 0.02f)); g.setColour (c); g.drawFittedText (full ? name : pk ("+ GUARDAR", "+ SAVE"), Rectangle<float> (31, 0, b.getWidth() - 35, b.getHeight()).toNearestInt(), Justification::centredLeft, 2, 0.8f);
}

//============================================================================== armado
LabScreen::LabScreen (Context& c, LessonRun& r) : teacher (c, r), ctx (c),
    favOnly (pk ("SOLO FAVORITOS", "FAVORITES ONLY"), Btn::Look::small), families ("", Btn::Look::sel), character ("", Btn::Look::sel), hear (pk ("ESCUCHAR", "LISTEN"), Btn::Look::small), saveAs (pk ("GUARDAR COMO...", "SAVE AS..."), Btn::Look::small),
    style ("", Btn::Look::sel), dice ("", Btn::Look::small), gen (i18n::tr ("GENERAR"), Btn::Look::bigLit), vari (i18n::tr ("VARIACIONES"), Btn::Look::big), mutate (i18n::tr ("MUTAR"), Btn::Look::big), surprise (i18n::tr ("SORPRESA"), Btn::Look::big), useSeed (i18n::tr ("USAR SEMILLA"), Btn::Look::big),
    slotA ("A", Btn::Look::big), slotB ("B", Btn::Look::big), copyAB ("", Btn::Look::small), saveCat ("", Btn::Look::sel), saveWhat ("", Btn::Look::sel), saveOk (i18n::tr ("GUARDAR"), Btn::Look::small), saveNo (pk ("CANCELAR", "CANCEL"), Btn::Look::small)
{
    setBounds (0, 0, 1280, 800); setInterceptsMouseClicks (false, true);
    auto put = [this] (Component& k, Rectangle<int> b, const char* help) { k.setBounds (b); k.getProperties().set ("help", help); addAndMakeVisible (k); };
    auto field = [&] (TextEditor& t, const String& hint, Rectangle<int> b, const char* help) { t.setFont (font (Face::c600, 15, 0.03f)); t.setIndents (9, 0); t.setJustification (Justification::centredLeft); t.setTextToShowWhenEmpty (hint, col::dim); put (t, b, help); };
    // PRESETS
    field (search, pk ("BUSCAR NOMBRE O TAG...", "SEARCH NAME OR TAG..."), { 31, 100, 296, 32 }, "ui:search"); search.onTextChange = [this] { applyFilters(); };
    put (favOnly, { 337, 100, 146, 34 }, "ui:favonly"); favOnly.setClickingTogglesState (true); favOnly.onClick = [this] { applyFilters(); };
    StringArray cn { pk ("TODOS", "ALL") }; for (auto& s : PresetManager::categories()) cn.add (i18n::tr (s)); int x = 31;
    for (int i = 0; i < cn.size(); ++i) { cats.push_back (std::make_unique<Pill> (Pill::Kind::chip, cn[i])); const int w = roundToInt (textW (cn[i], Face::c700, 12.5f, 0.04f)) + 24; put (*cats.back(), { x, 143, w, 26 }, "ui:filter"); x += w + 6; cats.back()->onClick = [this, i] { setCategory (i); }; }
    put (character, { 353, 173, 130, 20 }, "ui:filter");
    character.onClick = [this] { PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); const char* n[] = { "TODO CARÁCTER", "LIMPIO", "CÁLIDO", "SUCIO", "ROTO" }; for (int i = 0; i < 5; ++i) m.addItem (i + 1, i18n::tr (u8 (n[i])), true, i == charFilter); m.showMenuAsync (PopupMenu::Options().withTargetComponent (&character), [s = SafePointer<LabScreen> (this)] (int q) { if (s && q > 0) { s->charFilter = q - 1; s->applyFilters(); } }); };
    put (families, { 215, 173, 130, 20 }, "ui:family");
    families.onClick = [this] { PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); m.addItem (1, pk ("TODA FAMILIA", "ANY FAMILY"), true, family == 0); for (int i = 0; i < 10; ++i) m.addItem (i + 2, PresetManager::familyName (PresetManager::families[i]), true, family == i + 1); m.showMenuAsync (PopupMenu::Options().withTargetComponent (&families), [s = SafePointer<LabScreen> (this)] (int q) { if (s && q > 0) s->setFamily (q - 1); }); };
    for (int e = 0; e < numEngines; ++e) { faces.push_back (std::make_unique<Pill> (Pill::Kind::face, String(), e)); put (*faces.back(), { 29 + e * 51, 194, 48, 48 }, "ui:filter"); faces.back()->getProperties().set ("help", "ui:character_" + String (e)); faces.back()->onClick = [this, e] { toggleFace (e); }; }
    list.setModel (this); list.setRowHeight (30); list.setColour (ListBox::backgroundColourId, Colours::transparentBlack); list.setOutlineThickness (0); put (list, { 32, 283, 450, 298 }, "ui:list");
    for (int i = 0; i < 2; ++i) { loadHow.push_back (std::make_unique<Pill> (Pill::Kind::seg, i == 0 ? pk ("REEMPLAZAR TODO", "REPLACE ALL") : pk ("SUMAR A LO QUE TENGO", "ADD TO WHAT I HAVE"))); put (*loadHow.back(), { 31 + i * 226, 249, 226, 28 }, "ui:load_how"); loadHow.back()->onClick = [this, i] { setAdding (i == 1); }; }
    put (saveWhat, { 45, 630, 426, 28 }, "ui:save_what");
    saveWhat.onClick = [this] { PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); m.addItem (1, pk ("TODO EL SONIDO", "THE WHOLE SOUND"), true, saveEngine < 0); m.addSeparator(); for (int e : engineList()) m.addItem (e + 2, pk ("SOLO ", "ONLY ") + u8 (engines()[(size_t) e].character), true, saveEngine == e); m.showMenuAsync (PopupMenu::Options().withTargetComponent (&saveWhat), [s = SafePointer<LabScreen> (this)] (int q) { if (s && q > 0) s->setSaveEngine (q - 2); }); };
    put (card, { 31, 592, 452, 180 }, ""); card.setInterceptsMouseClicks (false, false); card.draw = [this] (Graphics& g) { drawCard (g); };
    put (hear, { 226, 728, 118, 34 }, "ui:list"); hear.lit = true; hear.icon = 3; hear.onClick = [this] { if (playing != -2) { ctx.proc.stopPreview(); playing = -2; hear.icon = 3; hear.repaint(); list.repaint(); } else listen (-1); };
    put (saveAs, { 351, 728, 122, 34 }, "ui:save"); saveAs.onClick = [this] { showSave (true); };
    field (saveName, pk ("NOMBRE DEL PRESET", "PRESET NAME"), { 45, 666, 250, 32 }, "ui:save"); field (saveTags, pk ("TAGS, SEPARADOS POR COMA", "TAGS, COMMA SEPARATED"), { 45, 706, 250, 32 }, "ui:save"); saveName.onReturnKey = [this] { doSave(); };
    put (saveCat, { 305, 668, 166, 28 }, "ui:save"); saveCat.onClick = [this] { PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); for (int i = 0; i < PresetManager::categories().size(); ++i) m.addItem (i + 1, i18n::tr (PresetManager::categories()[i]), true, i == saveCategory); m.showMenuAsync (PopupMenu::Options().withTargetComponent (&saveCat), [s = SafePointer<LabScreen> (this)] (int q) { if (s && q > 0) { s->saveCategory = q - 1; s->saveCat.setButtonText (i18n::tr (PresetManager::categories()[q - 1])); } }); };
    put (saveNo, { 305, 706, 78, 34 }, "ui:save"); put (saveOk, { 389, 706, 82, 34 }, "ui:save"); saveOk.lit = true; saveNo.onClick = [this] { showSave (false); }; saveOk.onClick = [this] { doSave(); };

    // GENERADOR
    for (int i = 0; i < 3; ++i) { modes.push_back (std::make_unique<Pill> (Pill::Kind::seg, i18n::tr (Gen::modeNames()[i]))); put (*modes.back(), { 523 + i * 124, 103, 124, 33 }, "ui:gen_mode"); modes.back()->onClick = [this, i] { ctx.proc.setGeneratorMode ((Gen::Mode) i); refreshGenerator(); }; }
    put (style, { 579, 151, 130, 28 }, "ui:style"); style.onClick = [this] { PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); const int cur = ctx.proc.generatorSettings().style; for (int i = 0; i < Gen::styleNames().size(); ++i) m.addItem (i + 1, i18n::tr (Gen::styleNames()[i]), true, i == cur); m.showMenuAsync (PopupMenu::Options().withTargetComponent (&style), [s = SafePointer<LabScreen> (this)] (int q) { if (s && q > 0) { s->ctx.proc.setGeneratorStyle (q - 1); s->refreshGenerator(); } }); };
    field (seed, {}, { 785, 149, 72, 32 }, "ui:seed"); seed.setInputRestrictions (6, "0123456789"); seed.setColour (TextEditor::textColourId, col::mustardHi); seed.onReturnKey = [this] { useSeed.triggerClick(); };
    put (dice, { 862, 149, 33, 34 }, "ui:seed"); dice.icon = 5; dice.onClick = [this] { seed.setText (String (Random::getSystemRandom().nextInt (999999) + 1), false); say (pk ("SEMILLA AL AZAR: TOCÁ USAR SEMILLA", "RANDOM SEED: PRESS USE SEED")); };
    put (amount, { 695, 190, 200, 26 }, "ui:mutate_amt"); amount.onMove = [this] (float v) { ctx.proc.setMutateAmount (v); };
    put (gen, { 523, 228, 190, 60 }, "ui:generate"); gen.px = 30; put (vari, { 721, 228, 174, 60 }, "ui:variations"); vari.px = 23;
    put (mutate, { 523, 295, 120, 42 }, "ui:mutate"); put (surprise, { 649, 295, 120, 42 }, "ui:surprise"); put (useSeed, { 775, 295, 120, 42 }, "ui:seed"); for (auto* b : { &mutate, &surprise, &useSeed }) b->px = 20;
    auto seedText = [this] { return pk ("Semilla ", "Seed ") + String (ctx.proc.lastSeed()); };
    auto generated = [this, seedText] (const String& title, std::function<void()> f) { ctx.act ('G', title, [this, f, seedText] { f(); ctx.proc.state.state.setProperty (presetName, seedText(), nullptr); }, seedText); say (title); };
    gen.onClick = [this, generated] { generated (i18n::tr ("GENERADO"), [this] { ctx.proc.generateSound(); }); };
    gen.onMenu = [this] { PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); auto& p = ctx.proc; m.addItem (1, pk ("SONIDO GENERADO ANTERIOR", "PREVIOUS GENERATED SOUND"), p.generatedIndex() > 0); m.addItem (2, pk ("SONIDO GENERADO SIGUIENTE", "NEXT GENERATED SOUND"), p.generatedIndex() < p.generatedCount() - 1); m.showMenuAsync (PopupMenu::Options().withTargetComponent (&gen), [s = SafePointer<LabScreen> (this)] (int q) { if (s && q > 0) s->ctx.act ('G', i18n::tr ("GENERADO"), [s, q] { if (q == 1) s->ctx.proc.previousGenerated(); else s->ctx.proc.nextGenerated(); }); }); };
    surprise.onClick = [this, generated] { generated (i18n::tr ("SORPRESA"), [this] { auto& r = Random::getSystemRandom(); ctx.proc.setGeneratorMode ((Gen::Mode) r.nextInt (3)); ctx.proc.setGeneratorStyle (r.nextInt (Gen::styleNames().size())); ctx.proc.generateSound(); }); };
    useSeed.onClick = [this, generated] { const int s = seed.getText().getIntValue(); if (s > 0) generated (i18n::tr ("SEMILLA"), [this, s] { ctx.proc.generateSound ((uint32) s); }); else say (pk ("ESCRIBÍ UN NÚMERO DE SEMILLA", "TYPE A SEED NUMBER")); };
    mutate.onClick = [this] { ctx.act ('M', i18n::tr ("MUTAR"), [this] { ctx.proc.mutateSound(); }, [this] { return String (roundToInt (amount.v * 100)) + "%"; }); say (i18n::tr ("MUTADO")); };
    vari.onClick = [this]
    {
        const auto base = (uint32) Random::getSystemRandom().nextInt (999990) + 1; auto v = std::make_shared<std::array<Snapshot, 4>>(); for (int i = 0; i < 4; ++i) (*v)[(size_t) i] = ctx.proc.variation (base + (uint32) i);
        PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); m.addSectionHeader (i18n::tr ("VARIACIONES")); for (int i = 0; i < 4; ++i) m.addItem (i + 1, i18n::tr (u8 ("VARIACIÓN")) + " " + String (i + 1));
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (&vari), [s = SafePointer<LabScreen> (this), v] (int r) { if (s && r > 0) s->ctx.act ('V', i18n::tr (u8 ("VARIACIÓN")), [s, v, r] { s->ctx.proc.applyWithHistory ((*v)[(size_t) r - 1]); }, [r] { return String (r) + pk (" de 4", " of 4"); }); });
    };
    const String on[] = { pk ("TODO", "ALL"), pk ("OSCILADORES", "OSCILLATORS"), pk ("FILTRO", "FILTER"), pk ("ENVOLVENTES", "ENVELOPES"), pk ("MODULACIÓN", "MODULATION") }; x = 523;
    for (int i = 0; i < 5; ++i) { only.push_back (std::make_unique<Pill> (Pill::Kind::chip, on[i])); const int w = roundToInt (textW (on[i], Face::c700, 12.5f, 0.04f)) + 18; put (*only.back(), { x, 377, w, 26 }, "ui:gen_only"); x += w + 4;
        only.back()->onClick = [this, i] { auto s = ctx.proc.generatorSettings().only; if (i == 0) s.clear(); else if (! s.erase (groupIds[i - 1])) s.insert (groupIds[i - 1]); if (s.size() == 4) s.clear(); ctx.proc.state.state.setProperty (ids::genOnly, Gen::joinLocks (s), nullptr); refreshGenerator(); }; }
    for (int e = 0; e < numEngines; ++e) lockIds.add (engines()[(size_t) e].id); lockIds.addArray ({ "macros", "character", "g:osc", "g:filter", "g:env", "g:mod" });
    const String gn[] = { "OSC", pk ("FILTRO", "FILTER"), "ENV", "MOD" };
    for (int i = 0; i < 11; ++i) { locks.push_back (std::make_unique<Pill> (Pill::Kind::lock, i < 9 ? String (engines()[(size_t) i].technical) : (i == 9 ? String ("MACROS") : i18n::tr (u8 ("CARÁCTER"))), i < 9 ? i : -1)); put (*locks.back(), { 523 + (i % 3) * 126, 444 + (i / 3) * 37, 120, 31 }, "ui:lock"); }
    for (int i = 0; i < 4; ++i) { groups.push_back (std::make_unique<Pill> (Pill::Kind::lock, gn[i])); put (*groups.back(), { 523 + i * 94, 628, 89, 31 }, "ui:lock"); }
    for (int i = 0; i < lockIds.size(); ++i) { auto* b = i < 11 ? locks[(size_t) i].get() : groups[(size_t) (i - 11)].get(); b->setClickingTogglesState (true); b->onClick = [this, i, b] { ctx.setLock (lockIds[i], b->getToggleState()); }; }
    put (statusLine, { 515, 706, 388, 62 }, ""); statusLine.setInterceptsMouseClicks (false, false);
    statusLine.draw = [this] (Graphics& g) { if (message.isNotEmpty()) { g.setFont (font (Face::c700, 14, 0.04f)); g.setColour (col::cream); g.drawFittedText (message, 0, 4, 388, 20, Justification::centred, 1, 0.7f); }
        v2::text (g, (ctx.proc.lastSeed() > 0 ? pk ("SEMILLA ACTUAL ", "CURRENT SEED ") + String (ctx.proc.lastSeed()) + u8 (" · ") : String()) + pk ("EDITANDO ", "EDITING ") + (ctx.proc.getABSlot() == 0 ? "A" : "B"), { 0, 30, 388, 20 }, Face::c700, 13, col::mustard, Justification::centred, 0.05f); };

    // COMPARAR
    put (slotA, { 935, 117, 62, 46 }, "ui:ab"); put (slotB, { 1003, 117, 62, 46 }, "ui:ab"); put (copyAB, { 1073, 117, 178, 46 }, "ui:copyab"); slotA.px = slotB.px = 28;
    auto slot = [this] (int s) { if (ctx.proc.getABSlot() == s) return; ctx.act ('B', s == 0 ? "A" : "B", [this, s] { ctx.proc.switchAB (s); }, [] { return pk ("Comparar", "Compare"); }); refresh(); }; slotA.onClick = [slot] { slot (0); }; slotB.onClick = [slot] { slot (1); };
    copyAB.onClick = [this] { ctx.proc.copyABToOther(); say (i18n::tr (ctx.proc.getABSlot() == 0 ? u8 ("A COPIADO EN B") : u8 ("B COPIADO EN A"))); requestDna(); };
    for (int i = 0; i < 3; ++i)
    {
        auto& s = snaps[(size_t) i]; s.i = i; put (s, { 935 + i * 107, 186, 102, 40 }, "ui:snapshot"); s.setMouseCursor (MouseCursor::PointingHandCursor);
        s.onClick = [this] (int k, bool menu)
        {
            const bool full = snaps[(size_t) k].full; if (! menu) { if (full) loadSnap (k); else saveSnap (k); return; } if (! full) return;
            PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); m.addItem (1, pk ("Volver a este sonido", "Back to this sound")); m.addItem (2, pk ("Reemplazar por el sonido actual", "Replace with the current sound")); m.addItem (3, pk ("Vaciar", "Clear"));
            m.showMenuAsync (PopupMenu::Options().withTargetComponent (&snaps[(size_t) k]), [z = SafePointer<LabScreen> (this), k] (int r) { if (! z) return; if (r == 1) z->loadSnap (k); if (r == 2) z->saveSnap (k); if (r == 3) z->clearSnap (k); });
        };
    }
    put (dnaView, { 921, 253, 342, 194 }, "ui:dna"); dnaView.draw = [this] (Graphics& g) { drawDna (g); };
    put (history, { 921, 463, 342, 118 }, "ui:history"); history.draw = [this] (Graphics& g) { drawHistory (g); };
    history.click = [this] (Point<float> p) { const int i = histFirst + (int) ((p.x - 9) / 65); if (p.x > 9 && p.y > 18 && p.y < 92 && i < (int) ctx.proc.timeline.all().size() && i < histFirst + 5) goToMoment (i); };
    history.wheel = [this] (float d) { histFirst = jlimit (0, jmax (0, (int) ctx.proc.timeline.all().size() - 5), histFirst + (d > 0 ? -1 : 1)); history.repaint(); };
    addAndMakeVisible (teacher); teacher.setBounds (921, 597, 342, 186);
    ctx.proc.addListener (this); showSave (false); setAdding (false); setEngine ((int) ctx.proc.state.state.getProperty (ids::selectedEngine, 0));
}
LabScreen::~LabScreen() { stopTimer(); ctx.proc.removeListener (this); ctx.proc.stopPreview(); list.setModel (nullptr); }

void LabScreen::setEngine (int e) { engine = e; teacher.setEngine (e); }
void LabScreen::visibilityChanged() { if (isVisible()) { ctx.proc.presets.rescan(); ctx.syncTimeline(); refresh(); startTimerHz (8); } else { stopTimer(); ctx.proc.stopPreview(); playing = -2; hear.icon = 3; } }
void LabScreen::timerCallback()
{
    if (playing != -2 && ! ctx.proc.isPreviewPlaying() && ! probe.isBusy()) { playing = -2; hear.icon = 3; hear.setButtonText (pk ("ESCUCHAR", "LISTEN")); hear.repaint(); list.repaint(); }
    if (dirty.exchange (false)) { quiet = 4; return; }          // algo se movio: espera medio segundo de calma
    if (quiet > 0 && --quiet == 0) { ctx.syncTimeline(); refresh(); }
}
void LabScreen::refresh() { quiet = 0; dirty.store (false); applyFilters(); refreshGenerator(); refreshCompare(); teacher.refresh(); card.repaint(); requestDna(); histFirst = jmax (0, jmin (histFirst, ctx.proc.timeline.current())); if (ctx.proc.timeline.current() > histFirst + 4) histFirst = ctx.proc.timeline.current() - 4; history.repaint(); }

//============================================================================== presets
void LabScreen::setAdding (bool b) { adding = b; for (int i = 0; i < 2; ++i) loadHow[(size_t) i]->setToggleState ((i == 1) == b, dontSendNotification); }
void LabScreen::setSaveEngine (int e)
{
    saveEngine = e; saveWhat.setButtonText (pk ("GUARDAR: ", "SAVE: ") + (e < 0 ? pk ("TODO EL SONIDO", "THE WHOLE SOUND") : pk ("SOLO ", "ONLY ") + u8 (engines()[(size_t) e].character)));
    const auto now = Gen::capture (ctx.proc.state); saveCategory = jmax (0, PresetManager::categories().indexOf (PresetManager::categoryFor (e < 0 ? now : Gen::onlyEngine (now, e)))); saveCat.setButtonText (i18n::tr (PresetManager::categories()[saveCategory])); card.repaint();
}
void LabScreen::setFamily (int i) { family = i; applyFilters(); }
const PresetManager::Preset* LabScreen::current() const { const auto n = ctx.proc.state.state.getProperty (presetName).toString(); if (n.isNotEmpty()) for (auto& p : ctx.proc.presets.all()) if (p.name == n) return &p; return nullptr; }
void LabScreen::setCategory (int i) { category = i; applyFilters(); }
void LabScreen::toggleFace (int e) { faceOn[(size_t) e] = ! faceOn[(size_t) e]; applyFilters(); }
String LabScreen::soundName() const { const auto n = ctx.proc.state.state.getProperty (presetName).toString(); return n.isEmpty() ? pk ("SONIDO INICIAL", "INIT SOUND") : n; }
std::vector<int> LabScreen::engineList() const { std::vector<int> v; for (int e = 0; e < numEngines; ++e) if (ctx.proc.state.getParameter (ids::engineOn (e))->getValue() > 0.5f) v.push_back (e); return v; }

void LabScreen::applyFilters()
{
    for (int i = 0; i < (int) cats.size(); ++i) cats[(size_t) i]->setToggleState (i == category, dontSendNotification);
    bool any = false; for (int e = 0; e < numEngines; ++e) { faces[(size_t) e]->setToggleState (faceOn[(size_t) e], dontSendNotification); any |= faceOn[(size_t) e]; }
    const char* cn[] = { "TODO CARÁCTER", "LIMPIO", "CÁLIDO", "SUCIO", "ROTO" }; character.setButtonText (i18n::tr (u8 (cn[charFilter])));
    families.setButtonText (family == 0 ? pk ("TODA FAMILIA", "ANY FAMILY") : PresetManager::familyName (PresetManager::families[family - 1]));
    const auto q = search.getText().trim().toLowerCase(); const auto& all = ctx.proc.presets.all(); filtered.clear();
    for (int i = 0; i < (int) all.size(); ++i)
    {
        const auto& p = all[(size_t) i]; if (favOnly.getToggleState() && ! p.favorite) continue; if (category > 0 && p.category != PresetManager::categories()[category - 1]) continue;
        if (family > 0 && p.family != PresetManager::families[family - 1]) continue;
        if (any) { bool hit = false; for (int e = 0; e < numEngines; ++e) hit |= faceOn[(size_t) e] && p.engineOn[(size_t) e]; if (! hit) continue; }
        if (charFilter > 0 && jlimit (0, 3, (int) (p.character * 4.0f)) != charFilter - 1) continue;
        if (q.isNotEmpty()) { bool m = p.name.toLowerCase().contains (q); for (auto& t : p.tags) m |= t.toLowerCase().contains (q);
            if (! m && p.factory) { m = p.description.toLowerCase().contains (q) || PresetManager::familyName (p.family).toLowerCase().contains (q) || PresetManager::useText (p.use).toLowerCase().contains (q); for (auto c : p.traits) m |= PresetManager::traitText ((char) c).contains (q); for (int e = 0; e < numEngines && ! m; ++e) m = p.engineOn[(size_t) e] && (String (engines()[(size_t) e].technical).toLowerCase().contains (q) || u8 (engines()[(size_t) e].character).toLowerCase().contains (q)); }
            if (! m) continue; }
        filtered.push_back (i);
    }
    list.updateContent(); list.repaint(); repaint (32, 283, 450, 298);
}

void LabScreen::paintListBoxItem (int row, Graphics& g, int w, int h, bool)
{
    if (row < 0 || row >= (int) filtered.size()) return;
    const auto& p = ctx.proc.presets.all()[(size_t) filtered[(size_t) row]]; const bool sel = p.name == soundName(), hy = p.category == PresetManager::categories()[4]; const float cy = (float) h * 0.5f;
    if (sel) { g.setColour (col::mustard.withAlpha (0.16f)); g.fillRect (0, 0, w, h); g.setColour (col::mustard); g.fillRect (0, 0, 3, h); }
    g.setColour (Colour (0xff241a11)); g.fillRect (0, h - 1, w, 1);
    g.setFont (font (Face::c700, 14.5f, 0.03f)); g.setColour (sel ? col::mustardHi : col::cream); g.drawFittedText (p.name.toUpperCase(), 14, 0, 192, h, Justification::centredLeft, 1, 0.75f);
    v2::text (g, hy || p.family == 0 ? i18n::tr (p.category) : PresetManager::familyName (p.family), { 212, 0, 84, (float) h }, Face::c700, 12.5f, hy ? col::mustardHi : col::orange, Justification::centredLeft, 0.02f);
    float x = 298; int n = 0; for (int e = 0; e < numEngines; ++e) if (p.engineOn[(size_t) e]) { if (++n > 3) break; g.drawImage (faceImage (e, false, realPx (g, 21)), { x, cy - 10.5f, 21, 21 }); x += 24; }
    if (p.factory) v2::text (g, "F", { (float) w - 58, 0, 16, (float) h }, Face::c700, 12, col::dim);
    g.setColour (p.favorite ? col::mustard : Colour (0xff4f4230)); g.fillPath (star ({ (float) w - 24, cy }, 7.5f));
}
void LabScreen::clickRow (int row, int x)
{
    if (row < 0 || row >= (int) filtered.size()) return; const int i = filtered[(size_t) row]; const auto p = ctx.proc.presets.all()[(size_t) i];
    if (x > list.getWidth() - 42) { ctx.proc.presets.setFavorite (p, ! p.favorite); ctx.proc.presets.rescan(); applyFilters(); if (ctx.onSound) ctx.onSound(); return; }
    if (! adding) ctx.act ('P', "PRESET", [this, p] { ctx.proc.applyWithHistory (p.values); }, [p] { return p.name; }, p.name);
    else ctx.act ('P', pk ("SUMAR", "ADD"), [this, p] { auto s = Gen::capture (ctx.proc.state); for (int e = 0; e < numEngines; ++e) if (p.engineOn[(size_t) e]) s = Gen::withEngine (s, p.values, e); ctx.proc.applyWithHistory (s); }, [p] { return p.name; }, pk ("Mi mezcla", "My blend"));
    say ((adding ? pk ("SUMADO", "ADDED") : i18n::tr ("CARGADO")) + ": " + p.name.toUpperCase());
    if (! ctx.proc.isBusyPlaying()) listen (-1);          // se escucha al tocarlo
}
void LabScreen::listen (int i)
{
    const auto now = Gen::capture (ctx.proc.state); const auto& all = ctx.proc.presets.all(); bool bass = false; Snapshot s = now;
    if (i >= 0) { const auto& p = all[(size_t) i]; s = SoundProbe::merge (now, p.values); bass = p.family == 'B' || p.name.toLowerCase().contains ("bajo") || p.name.toLowerCase().contains ("bass"); for (auto& t : p.tags) bass |= t.equalsIgnoreCase ("bajo") || t.equalsIgnoreCase ("bass"); }
    else { bass = soundName().toLowerCase().contains ("bajo"); for (auto& p : all) if (p.name == soundName() && p.family == 'B') bass = true; for (auto& p : all) if (p.name == soundName()) for (auto& t : p.tags) bass |= t.equalsIgnoreCase ("bajo"); }
    playing = i; hear.icon = 4; hear.setButtonText (pk ("PARAR", "STOP")); hear.repaint(); list.repaint();
    probe.listen (s, ctx.proc.getSampleRate(), bass, [z = SafePointer<LabScreen> (this), i] (SoundProbe::Audio a) { if (z && z->playing == i && z->isVisible()) z->ctx.proc.playPreview (a); });
}
void LabScreen::showSave (bool on)
{
    saving = on; for (Component* c : std::initializer_list<Component*> { &saveWhat, &saveName, &saveTags, &saveCat, &saveOk, &saveNo }) c->setVisible (on); if (on) saveWhat.toFront (false); hear.setVisible (! on); saveAs.setVisible (! on);
    if (on) { setSaveEngine (-1); saveName.clear(); saveTags.clear(); if (isShowing()) saveName.grabKeyboardFocus(); }
    card.repaint();
}
void LabScreen::doSave()
{
    const auto n = saveName.getText().trim(); if (n.isEmpty()) { say (i18n::tr ("PONELE UN NOMBRE")); return; }
    const bool ok = ctx.proc.presets.save (n, PresetManager::categories()[saveCategory], saveTags.getText(), false, saveEngine < 0 ? Gen::capture (ctx.proc.state) : Gen::onlyEngine (Gen::capture (ctx.proc.state), saveEngine), saveEngine < 0 ? ctx.rolesText() : String(), {}).existsAsFile();
    say (ok ? i18n::tr ("GUARDADO") + ": " + n.toUpperCase() : i18n::tr ("NO SE PUDO GUARDAR")); if (! ok) return;
    ctx.syncTimeline(); if (saveEngine < 0) ctx.proc.state.state.setProperty (presetName, n, nullptr); ctx.proc.presets.rescan(); showSave (false); applyFilters(); if (ctx.onSound) ctx.onSound();
}
void LabScreen::drawCard (Graphics& g)
{
    auto b = card.getLocalBounds().toFloat(); g.setColour (darkInset); g.fillRoundedRectangle (b, 6); g.setColour (col::line); g.drawRoundedRectangle (b.reduced (0.5f), 6, 1);
    if (saving) { v2::text (g, pk ("SE GUARDA EL SONIDO TAL COMO ESTÁ AHORA", "SAVES THE SOUND EXACTLY AS IT IS NOW"), { 14, 12, 424, 18 }, Face::c600, 12, col::soft, Justification::centredLeft, 0.03f); return; }
    const auto on = engineList(); const auto* p = current(); const String dot = u8 (" · ");
    const String n = soundName().toUpperCase(); v2::text (g, n, { 15, 5, 424, 32 }, Face::bebas, jmin (29.0f, 29.0f * 420 / textW (n, Face::bebas, 29, 0.03f)), col::mustardHi, Justification::centredLeft, 0.03f);
    auto line = [&g] (const String& t, float y, Face f, float px, Colour c, int rows = 1) { g.setFont (font (f, px, 0.02f)); g.setColour (c); g.drawFittedText (t, 15, (int) y, 424, rows * 16, Justification::topLeft, rows, 0.8f); };
    // familia · como se genera el sonido
    StringArray t; for (int e : on) t.add (engines()[(size_t) e].technical); String m;
    if (p != nullptr && p->family != 0) m << PresetManager::familyName (p->family) << dot;
    if (on.size() == 1) m << t[0] << dot << PresetManager::synthesisType (on[0]); else m << i18n::tr (PresetManager::categoryFor (Gen::capture (ctx.proc.state))) << dot << (on.size() > 4 ? String ((int) on.size()) + pk (" MOTORES", " ENGINES") : t.joinIntoString (" + "));
    if (p != nullptr) { for (auto& tg : p->tags) if (tg != u8 ("FÁBRICA")) m << dot << "#" << i18n::tr (tg.toUpperCase()).toLowerCase(); m << dot << (p->factory ? pk ("FÁBRICA", "FACTORY") : pk ("TUYO", "YOURS")); }
    line (m, 38, Face::c700, 13, col::orange);
    if (p != nullptr && p->description.isNotEmpty()) line (p->description, 56, Face::c600, 13.5f, col::cream, 2);
    if (p != nullptr && p->use != 0) line (pk ("USO: ", "USE: ") + PresetManager::useText (p->use), 90, Face::c600, 13, col::cream2);
    if (p != nullptr && p->traits.isNotEmpty()) { StringArray tr; for (auto c : p->traits) tr.add (PresetManager::traitText ((char) c)); line (tr.joinIntoString (dot), 108, Face::c600, 13, col::soft); }
    // motores, y en un hibrido que funcion cumple cada uno
    const bool roles = p != nullptr && p->roles.length() == (int) on.size(); const float step = on.size() > 4 ? 190.0f / (float) on.size() : (on.size() > 3 ? 48.0f : 62.0f), sz = jmin (30.0f, step - 5); float x = 17;
    for (size_t i = 0; i < on.size(); ++i) { Rectangle<float> f (roles && on.size() > 1 ? x + (step - 6 - sz) * 0.5f : x, 130, sz, sz); g.setColour (accentOf (on[i])); g.fillRoundedRectangle (f.expanded (2), 6); g.drawImage (faceImage (on[i], false, realPx (g, sz)), f); if (roles) v2::text (g, LayerAnalysis::roleName ((Role) (char) p->roles[(int) i]), { x - 4, 162, step + 2, 14 }, Face::c700, 10.5f, accentOf (on[i]), Justification::centred, 0); x += step; }
}

//============================================================================== generador y comparar
void LabScreen::refreshGenerator()
{
    const auto s = ctx.proc.generatorSettings(); for (int i = 0; i < 3; ++i) modes[(size_t) i]->setToggleState (i == (int) s.mode, dontSendNotification);
    style.setButtonText (i18n::tr (Gen::styleNames()[jlimit (0, Gen::styleNames().size() - 1, s.style)])); style.setEnabled (s.mode == Gen::Mode::style); style.setAlpha (s.mode == Gen::Mode::style ? 1.0f : 0.4f);
    amount.v = s.mutateAmount; amount.repaint(); if (! seed.hasKeyboardFocus (true)) seed.setText (ctx.proc.lastSeed() > 0 ? String (ctx.proc.lastSeed()) : String(), false);
    only[0]->setToggleState (s.only.empty(), dontSendNotification); for (int i = 0; i < 4; ++i) only[(size_t) i + 1]->setToggleState (s.only.count (groupIds[i]) > 0, dontSendNotification);
    ctx.refreshLocks(); for (int i = 0; i < lockIds.size(); ++i) (i < 11 ? locks[(size_t) i] : groups[(size_t) (i - 11)])->setToggleState (s.locks.count (lockIds[i]) > 0, dontSendNotification);
    statusLine.repaint();
}
String LabScreen::snapProp (int i) const { return "snapshot" + String (i); }
Snapshot LabScreen::snapSound (int i) const { Snapshot s; for (auto& t : StringArray::fromTokens (ctx.proc.state.state.getProperty (Identifier (snapProp (i))).toString(), ";", "")) { const int k = t.lastIndexOfChar ('='); if (k > 0) s.push_back ({ t.substring (0, k), t.substring (k + 1).getFloatValue() }); } return s; }
void LabScreen::saveSnap (int i)
{
    String t; for (auto& [id, v] : Gen::capture (ctx.proc.state)) t << id << "=" << String (v, 7) << ";";
    ctx.proc.state.state.setProperty (Identifier (snapProp (i)), t, nullptr); ctx.proc.state.state.setProperty (Identifier (snapProp (i) + "name"), soundName(), nullptr); snapSel = i; refreshCompare(); say (pk ("GUARDADO EN SNAPSHOT ", "SAVED IN SNAPSHOT ") + String::charToString ((juce_wchar) ('A' + i)));
}
void LabScreen::loadSnap (int i)
{
    auto s = snapSound (i); if (s.empty()) return; const String l = String::charToString ((juce_wchar) ('A' + i)), n = snaps[(size_t) i].name;
    ctx.act ('S', "SNAPSHOT", [this, s] { ctx.proc.applyWithHistory (s); }, [l] { return l; }, n); snapSel = i; refresh(); say ("SNAPSHOT " + l);
}
void LabScreen::clearSnap (int i) { ctx.proc.state.state.removeProperty (Identifier (snapProp (i)), nullptr); ctx.proc.state.state.removeProperty (Identifier (snapProp (i) + "name"), nullptr); if (snapSel == i) snapSel = -1; refreshCompare(); }
void LabScreen::refreshCompare()
{
    const int s = ctx.proc.getABSlot(); slotA.lit = s == 0; slotB.lit = s == 1; slotA.repaint(); slotB.repaint(); copyAB.setButtonText (s == 0 ? pk ("COPIAR A EN B", "COPY A TO B") : pk ("COPIAR B EN A", "COPY B TO A"));
    const auto now = Gen::capture (ctx.proc.state);
    for (int i = 0; i < 3; ++i) { auto& q = snaps[(size_t) i]; const auto v = snapSound (i); q.full = ! v.empty(); q.name = ctx.proc.state.state.getProperty (Identifier (snapProp (i) + "name")).toString(); q.sel = q.full && Gen::equal (v, now); q.repaint(); }
}
void LabScreen::requestDna()
{
    if (! isVisible()) return;
    auto ask = [this] (int k, const Snapshot& v) { auto& d = dna[(size_t) k]; if (v.empty()) { d = {}; return; } if (d.have && Gen::equal (d.of, v)) return; probe.measure (k, v, [z = SafePointer<LabScreen> (this), k, v] (SoundDna r) { if (z) { z->dna[(size_t) k] = { true, r, v }; z->dnaView.repaint(); } }); };
    ask (0, Gen::capture (ctx.proc.state)); const auto& o = ctx.proc.otherABSlot(); ask (1, o); dnaView.repaint();
}
void LabScreen::drawDna (Graphics& g)
{
    // 0 = lo que suena ahora, 1 = la otra memoria de A/B
    const bool isB = ctx.proc.getABSlot() == 1; const auto& now = dna[0]; const auto& other = dna[1]; const Point<float> c (91, 104); const float R = 56;
    auto pt = [&] (float v, int i, float r) { const float a = MathConstants<float>::twoPi * (float) i / 5; return Point<float> (c.x + std::sin (a) * r * v, c.y - std::cos (a) * r * v); };
    auto poly = [&] (const std::array<float, 5>& v) { Path p; for (int i = 0; i < 5; ++i) { const auto q = pt (jmax (0.03f, v[(size_t) i]), i, R); if (i == 0) p.startNewSubPath (q); else p.lineTo (q); } p.closeSubPath(); return p; };
    g.setColour (col::line); for (float l : { 0.33f, 0.66f, 1.0f }) g.strokePath (poly ({ l, l, l, l, l }), PathStrokeType (1)); for (int i = 0; i < 5; ++i) g.drawLine ({ c, pt (1, i, R) }, 1);
    const String sh[] = { "BRI", pk ("CUE", "BOD"), "MOV", "TEX", pk ("ESP", "SPA") }, lg[] = { pk ("BRILLO", "BRIGHTNESS"), pk ("CUERPO", "BODY"), pk ("MOVIMIENTO", "MOVEMENT"), pk ("TEXTURA", "TEXTURE"), pk ("ESPACIO", "SPACE") };
    for (int i = 0; i < 5; ++i) v2::text (g, sh[i], Rectangle<float> (34, 14).withCentre (pt (1, i, R + 13)), Face::c700, 12, col::soft, Justification::centred, 0.02f);
    if (other.have) { Path d; const float ds[] = { 4, 3 }; PathStrokeType (1.6f).createDashedStroke (d, poly (other.d.v), ds, 2); g.setColour (blueB); g.fillPath (d); }
    if (now.have) { const auto p = poly (now.d.v); g.setColour (col::mustard.withAlpha (0.25f)); g.fillPath (p); g.setColour (col::mustard); g.strokePath (p, PathStrokeType (2)); }
    for (int i = 0; i < 5; ++i)
    {
        const float y = 22.0f + (float) i * 28; v2::text (g, lg[i], { 178, y, 110, 14 }, Face::c700, 12, col::cream, Justification::centredLeft, 0.03f); Rectangle<float> b (178, y + 16, 122, 6); g.setColour (Colours::black); g.fillRoundedRectangle (b, 3);
        if (now.have) { const float v = now.d.v[(size_t) i]; g.setColour (col::mustard); g.fillRoundedRectangle (b.withWidth (jmax (3.0f, b.getWidth() * v)), 3); v2::text (g, String (roundToInt (v * 100)), { 304, y + 9, 32, 18 }, Face::c700, 14, col::mustardHi, Justification::centred, 0); }
        if (other.have) { g.setColour (blueB); g.fillRect (b.getX() + b.getWidth() * other.d.v[(size_t) i] - 1, b.getY() - 3, 2.0f, 12.0f); }
    }
    g.setColour (col::mustard); g.fillRect (178, 162, 9, 9); v2::text (g, isB ? "B" : "A", { 190, 158, 14, 17 }, Face::c700, 12, col::mustard); if (other.have) { g.setColour (blueB); g.fillRect (211, 160, 2, 13); v2::text (g, isB ? "A" : "B", { 215, 158, 14, 17 }, Face::c700, 12, blueB); }
    g.setFont (font (Face::c600, 11, 0.02f)); g.setColour (col::dim); g.drawFittedText (! now.have ? pk ("MIDIENDO...", "MEASURING...") : (now.d.silent ? pk ("NO SUENA", "SILENT") : pk ("MEDIDO EN UN DO3 · ORIENTATIVO", "MEASURED ON A C3 · A GUIDE")), 60, 176, 222, 15, Justification::centred, 1, 0.8f);
}
void LabScreen::goToMoment (int i)
{
    ctx.syncTimeline(); auto& tl = ctx.proc.timeline; if (i >= (int) tl.all().size()) return; const auto m = tl.all()[(size_t) i];
    ctx.proc.applyWithHistory (m.sound); tl.select (i); ctx.proc.state.state.setProperty (presetName, m.name, nullptr); const int f = histFirst; if (ctx.onSound) ctx.onSound(); histFirst = f; history.repaint(); say (pk ("VOLVISTE A: ", "BACK TO: ") + m.title + " " + m.sub);
}
void LabScreen::drawHistory (Graphics& g)
{
    const auto& tl = ctx.proc.timeline; const int n = jmin (5, (int) tl.all().size() - histFirst);
    if (n > 1) { g.setColour (Colour (0xff5b4a30)); g.fillRect (41.0f, 39.0f, 65.0f * (float) (n - 1), 2.0f); }
    for (int k = 0; k < n; ++k)
    {
        const auto& m = tl.all()[(size_t) (k + histFirst)]; const bool cur = k + histFirst == tl.current(); const Point<float> c (41.0f + (float) k * 65, 40);
        if (cur) { g.setColour (Colour (0x40ffbe3c)); g.fillEllipse (Rectangle<float> (36, 36).withCentre (c)); } g.setColour (cur ? col::mustard : Colour (0xff1c120b)); g.fillEllipse (Rectangle<float> (26, 26).withCentre (c)); g.setColour (cur ? col::mustardHi : Colour (0xff7d6646)); g.drawEllipse (Rectangle<float> (26, 26).withCentre (c), 1.5f);
        v2::text (g, String::charToString (m.kind), Rectangle<float> (26, 26).withCentre (c), Face::c700, 14, cur ? col::ink : col::cream, Justification::centred, 0);
        v2::text (g, m.title, { c.x - 32, 56, 64, 14 }, Face::c700, 11, cur ? col::mustardHi : col::cream, Justification::centred, 0); g.setFont (font (Face::c600, 11.5f)); g.setColour (col::cream2); g.drawFittedText (m.sub, Rectangle<float> (c.x - 31, 69, 62, 26).toNearestInt(), Justification::centredTop, 2, 0.75f);
    }
    v2::text (g, pk ("CLICK EN UN PUNTO PARA VOLVER A ESE SONIDO", "CLICK A DOT TO GO BACK TO THAT SOUND"), { 0, 98, 342, 15 }, Face::c600, 11, col::dim, Justification::centred, 0.03f);
}

//============================================================================== parte fija
void LabScreen::drawStatic (Graphics& g)
{
    module (g, { 16, 78, 480, 706 }, "PRESETS"); module (g, { 508, 78, 400, 706 }, i18n::tr ("GENERADOR"));
    module (g, { 920, 78, 344, 160 }, pk ("COMPARAR", "COMPARE")); module (g, { 920, 252, 344, 196 }, "SOUND DNA"); module (g, { 920, 462, 344, 120 }, pk ("HISTORIAL", "HISTORY")); module (g, { 920, 596, 344, 188 }, pk ("MAESTRO", "TEACHER"));
    auto lab = [&] (const String& t, float x, float y, Colour c = col::cream, float px = 13) { v2::text (g, t, { x, y, 340, 18 }, Face::c700, px, c, Justification::centredLeft, 0.05f); };
    lab (pk ("FILTRAR POR PERSONAJE Y FAMILIA", "FILTER BY CHARACTER AND FAMILY"), 31, 174, col::soft, 12); g.setColour (Colour (0xff0b0705)); g.fillRoundedRectangle (31, 282, 452, 300, 5); g.setColour (col::line); g.drawRoundedRectangle (31.5f, 282.5f, 451, 299, 5, 1);
    lab (pk ("ESTILO", "STYLE"), 523, 156); lab (pk ("SEMILLA", "SEED"), 726, 156); lab (pk ("INTENSIDAD DE MUTACIÓN", "MUTATION AMOUNT"), 523, 194);
    lab (pk ("QUÉ CAMBIAR AL GENERAR", "WHAT CHANGES WHEN GENERATING"), 523, 353); lab (pk ("BLOQUEOS", "LOCKS"), 523, 420); v2::text (g, pk ("LO BLOQUEADO NO CAMBIA", "LOCKED THINGS DON'T CHANGE"), { 655, 421, 240, 16 }, Face::c600, 12, col::soft, Justification::centredRight, 0.03f);
    lab (pk ("GRUPOS DE PARÁMETROS", "PARAMETER GROUPS"), 523, 603); v2::text (g, pk ("CLICK DERECHO EN UNA PERILLA = BLOQUEAR SOLO ESA", "RIGHT-CLICK A KNOB = LOCK JUST THAT ONE"), { 515, 670, 388, 18 }, Face::c600, 12, col::soft, Justification::centred, 0.03f);
    lab ("A / B", 935, 98, col::soft, 12); lab ("SNAPSHOTS", 935, 167, col::soft, 12); v2::text (g, pk ("CLICK DERECHO = REEMPLAZAR", "RIGHT-CLICK = REPLACE"), { 1050, 168, 201, 16 }, Face::c600, 11, col::dim, Justification::centredRight, 0.03f);
}
}
