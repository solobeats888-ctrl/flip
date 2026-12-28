#include "Editor2.h"
#include "../Help/I18n.h"
#include "../Help/Help.h"
#include "../UI/Theme.h"

using namespace juce;
using namespace flipper;
using namespace flipper::v2;
static const Identifier v2Width { "v2Width" };

void FlipperEditorV2::Lcd::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setGradientFill (ColourGradient::vertical (Colour (0xff0b0f08), 0, Colour (0xff141a0e), b.getBottom())); g.fillRoundedRectangle (b, 5);
    g.setColour (Colour (0xff2c3520)); g.drawRoundedRectangle (b.reduced (0.5f), 5, 1);
    g.setColour (Colour (0xff9bb860)); const float cy = b.getCentreY();
    g.fillPath (arrow ({ 15, cy - 6, 11, 12 }, 0));
    const float w = jmin (textW (name.toUpperCase(), Face::c700, 17, 0.05f) + 4, b.getWidth() - reserved());
    v2::text (g, name.toUpperCase(), { 42, 0, w, b.getHeight() }, Face::c700, 17, Colour (0xffd6f08a), Justification::centredLeft, 0.05f);
    g.setColour (Colour (0xff9bb860)); g.fillPath (arrow ({ 42 + w + 14, cy - 6, 11, 12 }, 1));
    g.setFont (font (Face::c600, 12, 0.06f)); g.setColour (col::scopeText);
    if (reserved() > 200) g.drawFittedText (meta, Rectangle<float> (42 + w + 36, 0, b.getWidth() - 42 - w - 36 - 34, b.getHeight()).toNearestInt(), Justification::centredRight, 1, 0.7f);
    g.setColour (fav ? col::mustard : Colour (0xff3f4a2a)); g.fillPath (star ({ b.getRight() - 18, cy }, 7.5f));
}
void FlipperEditorV2::Lcd::mouseUp (const MouseEvent& e)
{
    const float w = jmin (textW (name.toUpperCase(), Face::c700, 17, 0.05f) + 4, (float) getWidth() - reserved());
    if (! onAction || e.mods.isPopupMenu()) return;
    if (e.position.x < 36) onAction (-1); else if (e.position.x > (float) getWidth() - 34) onAction (0);
    else if (std::abs (e.position.x - (42 + w + 19)) < 14) onAction (1);
}

FlipperEditorV2::FlipperEditorV2 (FlipperProcessor& p) : AudioProcessorEditor (p), ctx (p), proc (p)
{
    setLookAndFeel (&lnf);
    for (int i = 0; i < proc.getParameters().size(); ++i)
        if (auto* r = dynamic_cast<RangedAudioParameter*> (proc.getParameters()[i])) paramIndex[r->getParameterID()] = i;
    addAndMakeVisible (root); root.setBounds (0, 0, W, H); root.addMouseListener (&rightClick, true);
    fixed.draw = [this] (Graphics& g) { drawFixed (g); };
    current = (UiMode) (int) proc.state.state.getProperty (ids::uiMode, 0);
    build();
    tips = std::make_unique<HelpTooltipWindow> (this); tips->setLookAndFeel (&lnf);
    i18n::changes().addChangeListener (this);
    for (int e = 0; e < numEngines; ++e) proc.state.addParameterListener (ids::engineOn (e), this);
    proc.mod->onRoutesChanged = [safe = SafePointer<FlipperEditorV2> (this)] { if (safe && safe->design) { safe->design->routesChanged(); safe->play->routesChanged(); } };
    ctx.onLevels = [this] { if (play) play->engineStates(); };
    ctx.onLearnChanged = [this] { if (ctx.learn != 0 && current != UiMode::design) setMode (UiMode::design); design->learnChanged(); };

    setResizable (true, true); setResizeLimits (W * 3 / 4, H * 3 / 4, W * 3 / 2, H * 3 / 2);
    getConstrainer()->setFixedAspectRatio ((double) W / H);
    // las sesiones viejas guardaron el ancho de la ventana vertical en otra propiedad: aca no se usa
    const int w = jlimit (W * 3 / 4, W * 3 / 2, (int) proc.state.state.getProperty (v2Width, W));
    setSize (w, roundToInt (w * (double) H / W));
    if (! proc.license->isActive()) startTimer (1000);

   #if ! FLIPPER_SNAPSHOT
    // igual que antes: sin activar se muestra la prueba; la primera vez, despues arranca el recorrido
    const bool showLicense = ! proc.license->isActive();
    if (! i18n::tutorialSeen())
    {
        i18n::setTutorialSeen (true);
        if (showLicense) tourAfterLicense = true;
        else Timer::callAfterDelay (700, [safe = SafePointer<FlipperEditorV2> (this)] { if (safe) safe->startTour(); });
    }
    if (showLicense) license->open();
   #endif
}

FlipperEditorV2::~FlipperEditorV2()
{
    stopTimer(); cancelPendingUpdate(); proc.mod->onRoutesChanged = nullptr;
    for (int e = 0; e < numEngines; ++e) proc.state.removeParameterListener (ids::engineOn (e), this);
    i18n::changes().removeChangeListener (this); root.removeMouseListener (&rightClick);
    if (tips) tips->setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void FlipperEditorV2::build()
{
    root.removeAllChildren(); btns.clear(); tour = nullptr; const bool lic = license != nullptr && license->isVisible(); license = nullptr; coach = nullptr; lab = nullptr; play = nullptr; design = nullptr; ctx.learn = 0;
    fixed.setBounds (0, 0, W, H); root.addAndMakeVisible (fixed);
    auto add = [this] (const String& t, Btn::Look l, Rectangle<int> r, const char* help) { btns.push_back (std::make_unique<Btn> (t, l)); auto* b = btns.back().get(); b->setBounds (r); b->getProperties().set ("help", help); root.addAndMakeVisible (*b); return b; };
    const Rectangle<int> mr[] = { { 221, 15, 90, 29 }, { 317, 15, 97, 29 }, { 420, 15, 73, 29 } };
    const char* mt[] = { "JUGAR", "DISEÑO", "LAB" }; const char* mh[] = { "ui:mode_play", "ui:mode_design", "ui:mode_lab" };
    for (int i = 0; i < 3; ++i) { mode[i] = add (String::fromUTF8 (mt[i]), Btn::Look::mode, mr[i], mh[i]); mode[i]->onClick = [this, i] { setMode ((UiMode) i); }; }
    lcd.setBounds (513, 9, 427, 41); root.addAndMakeVisible (lcd);
    lcd.onAction = [this] (int a)
    {
        if (a != 0) { stepPreset (a); return; }
        for (auto& pr : proc.presets.all()) if (pr.name == lcd.name) { proc.presets.setFavorite (pr, ! pr.favorite); break; }
        proc.presets.rescan(); ctx.onSound();
    };
    slotA = add ("A", Btn::Look::small, { 978, 13, 33, 37 }, "ui:ab"); slotB = add ("B", Btn::Look::small, { 1015, 13, 34, 37 }, "ui:ab");
    slotA->onClick = [this] { ctx.act ('B', "A", [this] { proc.switchAB (0); }, [] { return i18n::pick ("Comparar", "Compare"); }); }; slotB->onClick = [this] { ctx.act ('B', "B", [this] { proc.switchAB (1); }, [] { return i18n::pick ("Comparar", "Compare"); }); };
    auto* un = add ("", Btn::Look::small, { 1063, 13, 34, 37 }, "ui:undo"); un->icon = 0; un->onClick = [this] { ctx.syncTimeline(); proc.undo(); ctx.syncTimeline(); ctx.onSound(); };
    auto* re = add ("", Btn::Look::small, { 1101, 13, 34, 37 }, "ui:redo"); re->icon = 1; re->onClick = [this] { proc.redo(); ctx.syncTimeline(); ctx.onSound(); };
    langEs = add ("ES", Btn::Look::small, { 1149, 13, 35, 37 }, "ui:language"); langEn = add ("EN", Btn::Look::small, { 1188, 13, 36, 37 }, "ui:language");
    langEs->onClick = [] { i18n::setLanguage (i18n::Lang::es); }; langEn->onClick = [] { i18n::setLanguage (i18n::Lang::en); };
    auto* q = add ("?", Btn::Look::small, { 1228, 13, 34, 37 }, "ui:help2"); q->px = 18; q->onClick = [this] { scaleMenu(); };

    design = std::make_unique<DesignScreen> (ctx); root.addChildComponent (*design);
    design->onStaticChanged = [this] { fixed.invalidate(); };
    design->onEngine = [this] (int e) { selectEngine (e); }; design->onBack = [this] { setMode (UiMode::play); };
    design->setEngine (jlimit (0, numEngines - 1, (int) proc.state.state.getProperty (ids::selectedEngine, 0)));
    play = std::make_unique<PlayScreen> (ctx); root.addChildComponent (*play);
    play->onStaticChanged = [this] { if (current == UiMode::play) fixed.invalidate(); };
    play->onEngine = [this] (int e) { selectEngine (e); };
    play->onTeacher = [this] { setMode (UiMode::lab); lab->teacher.ask(); };
    play->onSoundChanged = [this] { refreshHeader(); };
    play->setEngine (design->getEngine());
    lab = std::make_unique<LabScreen> (ctx, lesson); root.addChildComponent (*lab); lab->teacher.onGo = [this] { goToStep(); };
    coach = std::make_unique<Coach> (ctx, lesson); root.addChildComponent (*coach); coach->locate = [this] { return locateStep(); };
    lesson.onChange = [this] { lab->teacher.refresh(); if (current != UiMode::lab && lesson.active()) goToStep(); else coach->setVisible (false); };
    ctx.audition = [this]
    {
        if (proc.isBusyPlaying()) return; if (ear == nullptr) ear = std::make_unique<SoundProbe>();
        const String n = proc.state.state.getProperty (presetName).toString(); bool bass = n.containsIgnoreCase ("bajo") || n.containsIgnoreCase ("bass"); for (auto& p : proc.presets.all()) if (p.name == n && p.family == 'B') bass = true;
        ear->listen (SoundGenerator::capture (proc.state), proc.getSampleRate(), bass, [z = juce::Component::SafePointer<FlipperEditorV2> (this)] (SoundProbe::Audio a) { if (z) z->proc.playPreview (a); });
    };
    ctx.onSound = [this] { refreshHeader(); if (current == UiMode::lab) lab->refresh(); };
    demo.setBounds (818, 13, 122, 34); root.addChildComponent (demo); demo.onClick = [this] { license->open(); };
    tour = std::make_unique<Tour2> (ctx); root.addChildComponent (*tour); tour->locate = [this] (const String& t) { return locateTour (t); };
    license = std::make_unique<License2>(); root.addChildComponent (*license);
    license->onClosed = [this] { refreshDemo(); if (tourAfterLicense) { tourAfterLicense = false; startTour(); } };
    ctx.refreshLocks(); proc.presets.rescan(); setMode (current); refreshHeader(); refreshDemo(); if (lic) license->open();
}

void FlipperEditorV2::setMode (UiMode m)
{
    current = m; proc.state.state.setProperty (ids::uiMode, (int) m, nullptr);
    if (m != UiMode::design && ctx.learn != 0) ctx.setLearn (0);
    for (int i = 0; i < 3; ++i) mode[i]->setToggleState (i == (int) m, dontSendNotification);
    design->setVisible (m == UiMode::design); play->setVisible (m == UiMode::play); lab->setVisible (m == UiMode::lab);
    if (lesson.active() && m != UiMode::lab && ! coach->isVisible()) { coach->setVisible (true); coach->refresh(); coach->toFront (false); } else if (m == UiMode::lab) coach->setVisible (false); design->dock.updateTimer();
    fixed.invalidate();
}
void FlipperEditorV2::selectEngine (int e) { proc.state.state.setProperty (ids::selectedEngine, e, nullptr); design->setEngine (e); play->setEngine (e); lab->setEngine (e); }

void FlipperEditorV2::drawFixed (Graphics& g)
{
    screenBackground (g);
    // cabecera
    g.setGradientFill (ColourGradient::vertical (Colour (0xff1a110b), 0, Colour (0xff0c0805), 58)); g.fillRect (0, 0, W, 58);
    g.setColour (Colours::black); g.fillRect (0, 58, W, 2); g.setColour (Colour (0xff4a3520)); g.fillRect (0, 60, W, 1);
    auto logo = theme::image ("main_playfield_jpg").getClippedImage ({ 112, 12, 688, 200 });
    Rectangle<float> lr (16, 3, 185.8f, 54);
    const float sc = jmax (0.1f, g.getInternalContext().getPhysicalPixelScaleFactor());
    g.drawImage (shrink (logo, roundToInt (lr.getWidth() * sc), roundToInt (lr.getHeight() * sc)), lr);
    for (int s = 0; s < 2; ++s)
    {
        auto e = lr.withWidth (12).withX (s == 0 ? lr.getX() : lr.getRight() - 12);
        g.setGradientFill (ColourGradient (Colour (0xff130c08), s == 0 ? e.getX() : e.getRight(), 0, Colour (0x00130c08), s == 0 ? e.getRight() : e.getX(), 0, false)); g.fillRect (e);
    }
    Rectangle<float> m (216, 10, 283, 39); g.setColour (Colour (0xff0a0705)); g.fillRoundedRectangle (m, 6); g.setColour (col::line); g.drawRoundedRectangle (m.reduced (0.5f), 6, 1);
    v2::text (g, "A/B", { 952, 14, 24, 32 }, Face::c600, 11, col::dim, Justification::centredLeft, 0.08f);
    if (current == UiMode::design) { design->drawStatic (g); return; }
    if (current == UiMode::play) { play->drawStatic (g); return; }
    lab->drawStatic (g);
}

void FlipperEditorV2::resized()
{
    root.setTransform (AffineTransform::scale ((float) getWidth() / (float) W));
    proc.state.state.setProperty (v2Width, getWidth(), nullptr);
}
void FlipperEditorV2::setScalePercent (int pc) { setSize (W * pc / 100, H * pc / 100); }

void FlipperEditorV2::scaleMenu()
{
    PopupMenu m; m.setLookAndFeel (&lnf); m.addItem (3, i18n::pick ("Recorrido de esta pantalla", "Tour of this screen")); m.addSectionHeader (i18n::pick ("TAMAÑO DE LA VENTANA", "WINDOW SIZE"));
    for (int pc : { 100, 125, 150 }) m.addItem (pc, String (pc) + "%  (" + String (W * pc / 100) + " x " + String (H * pc / 100) + ")", true, getWidth() == W * pc / 100);
    m.addSectionHeader (i18n::pick ("TABLERO", "BOARD")); const bool an = proc.state.state.getProperty (ids::animOn, true), sf = proc.state.state.getProperty (ids::sfxOn, false);
    m.addItem (1, i18n::pick ("Animaciones de los personajes", "Character animations"), true, an); m.addItem (2, i18n::pick ("Sonidos del tablero", "Board sounds"), true, sf);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (btns.back().get()), [safe = SafePointer<FlipperEditorV2> (this), an, sf] (int r)
    {
        if (! safe || r == 0) return; if (r == 3) { safe->startTour(); return; } auto& st = safe->proc.state.state;
        if (r == 1) { st.setProperty (ids::animOn, ! an, nullptr); safe->play->animations().setEnabled (! an); } else if (r == 2) { st.setProperty (ids::sfxOn, ! sf, nullptr); safe->proc.sfx.enabled.store (! sf); } else safe->setScalePercent (r);
    });
}

void FlipperEditorV2::startTour()
{
    if (lesson.active()) lesson.stop();
    if (ctx.learn != 0) ctx.setLearn (0);
    tour->start (tour2 (current == UiMode::play ? String ("play") : current == UiMode::lab ? String ("lab") : "design" + String (design->getEngine())), design->getEngine());
    if (tour->isShowing()) tour->grabKeyboardFocus();
}
Rectangle<int> FlipperEditorV2::locateTour (const String& t)
{
    if (t == "dock") { if (! design->dock.isOpen()) design->dock.setOpen (true); return design->dock.area().toNearestInt(); }
    const auto kind = t.substring (0, 2); StringArray p; p.addTokens (t.substring (2), ",", "");
    if (kind == "r:") return { p[0].getIntValue(), p[1].getIntValue(), p[2].getIntValue(), p[3].getIntValue() };
    Rectangle<int> all;
    if (kind == "m:" || kind == "c:")
        for (auto& id : p)
        {
            design->page()->reveal (id); auto r = design->page()->controlRect (id); if (r.isEmpty()) return {};
            if (kind == "m:") r = design->page()->moduleAt (r.getCentre().toFloat()).toNearestInt();
            all = all.isEmpty() ? r : all.getUnion (r);
        }
    return all;
}
/** Cartelito de la prueba. Si se termina con el plugin abierto, se tapa hasta activar. */
void FlipperEditorV2::refreshDemo()
{
    demo.update(); const bool on = ! proc.license->isActive(); demo.setVisible (on);
    const Rectangle<int> r (513, 9, on ? 295 : 427, 41); if (lcd.getBounds() != r) { lcd.setBounds (r); lcd.repaint(); }
    if (! on) stopTimer();
    if (! proc.license->canPlay() && ! license->isVisible()) { if (tour->isVisible()) tour->close(); license->open(); }
}

void FlipperEditorV2::goToStep()
{
    if (! lesson.active()) return;
    if (lesson.index() == 1)      // igual que siempre: trabaja sobre tu sonido y solo prende el motor de la receta
    {
        const int e = lesson.get()->engine; auto set = [this] (const String& id, float v) { auto* p = proc.state.getParameter (id); p->beginChangeGesture(); p->setValueNotifyingHost (v); p->endChangeGesture(); };
        if (proc.state.getParameter (ids::engineOn (e))->getValue() < 0.5f) { proc.pushHistory(); set (ids::engineOn (e), 1.0f); if (proc.state.getParameter (ids::engineLevel (e))->getValue() < 0.3f) set (ids::engineLevel (e), 0.7f); }
    }
    const auto& t = lesson.step().target; const auto m = t == ids::character || t.startsWith ("macro_") || t == "ui:favorite" ? UiMode::play : UiMode::design;
    if (design->getEngine() != lesson.get()->engine) selectEngine (lesson.get()->engine);
    if (current != m) setMode (m);
    coach->setVisible (true); coach->toFront (false); coach->refresh();
}

/** Zona del paso: una perilla, un modulo entero ("band:...") o nada (cartel al centro). */
Rectangle<int> FlipperEditorV2::locateStep()
{
    String t = lesson.step().target; if (t.isEmpty()) return {};
    if (current == UiMode::play)
    {
        for (auto* c : play->getChildren()) if (c->isVisible() && c->getProperties()["help"].toString() == t) { if (auto* k = dynamic_cast<Knob*> (c)) return k->face().expanded (8).withTrimmedBottom (-52).getSmallestIntegerContainer(); return c->getBounds(); }
        return {};
    }
    const int e = lesson.get()->engine; const String pre = String (engines()[(size_t) e].id) + "_"; bool band = t.startsWith ("band:");
    if (band)
    {
        const String b = t.substring (5); auto has = [&] (const char* s) { return b.startsWith (String::fromUTF8 (s)); }; const bool ampPrefix = e == 0 || e == 1 || e == 6;
        if (has ("BANCO DE OSC")) t = pre + "osc2_wave"; else if (has ("CONTORNO DEL FILTRO") || has ("ENVOLVENTE DEL FILTRO")) t = pre + "f_decay"; else if (has ("CONTORNO DE VOL") || has ("ENVOLVENTE DE VOL")) t = pre + (ampPrefix ? "a_decay" : "decay");
        else if (has ("ENV-1")) t = pre + "e1_decay"; else if (has ("ENV-2")) t = pre + "e2_decay"; else if (has ("ENV") || has ("ADSR")) t = pre + "decay"; else if (has ("VCF") || has ("FILTRO")) t = pre + "cutoff";
        else if (has ("LFO")) t = pre + "lfo_rate"; else if (has ("ARPEGIADOR")) t = "arp_gate"; else if (has ("FUENTES")) t = pre + "sub"; else if (has ("NIVEL DE LOS 6")) t = pre + "op3_level"; else if (has ("MATRIZ")) t = pre + "pin_33";
        else if (has ("OSCILADOR 3")) t = pre + "osc3_rate"; else if (has ("OSCILADOR B")) t = pre + "b_fine"; else if (has ("TRAPEZOIDE")) t = pre + "env_decay"; else if (has ("MEZCLADOR")) t = pre + "mix1";
    }
    design->page()->reveal (t); const auto r = design->page()->controlRect (t);
    if (band && ! r.isEmpty()) return design->page()->moduleAt (r.getCentre().toFloat()).toNearestInt();
    return r;
}

void FlipperEditorV2::stepPreset (int d)
{
    const auto& all = proc.presets.all(); if (all.empty()) return;
    int i = -1; for (int k = 0; k < (int) all.size(); ++k) if (all[(size_t) k].name == lcd.name) i = k;
    i = i < 0 ? 0 : (i + d + (int) all.size()) % (int) all.size();
    const auto p = all[(size_t) i]; ctx.act ('P', "PRESET", [this, p] { proc.applyWithHistory (p.values); }, [p] { return p.name; }, p.name); ctx.audition();
}

void FlipperEditorV2::refreshHeader()
{
    const String name = proc.state.state.getProperty (presetName).toString();
    lcd.name = name.isEmpty() ? i18n::pick ("SONIDO INICIAL", "INIT SOUND") : name; lcd.fav = false;
    for (auto& p : proc.presets.all()) if (p.name == name) lcd.fav = p.favorite;
    if (name.isEmpty()) lcd.fav = false;
    StringArray on; for (int e = 0; e < numEngines; ++e) if (proc.state.getParameter (ids::engineOn (e))->getValue() > 0.5f) on.add (engines()[(size_t) e].technical);
    lcd.meta = i18n::tr (PresetManager::categoryFor (SoundGenerator::capture (proc.state))) + String::fromUTF8 (" · ") + on.joinIntoString (" + ");
    lcd.repaint();
    slotA->setToggleState (proc.getABSlot() == 0, dontSendNotification); slotB->setToggleState (proc.getABSlot() == 1, dontSendNotification);
    langEs->setToggleState (! i18n::english(), dontSendNotification); langEn->setToggleState (i18n::english(), dontSendNotification);
}

void FlipperEditorV2::handleAsyncUpdate() { design->engineStates(); play->engineStates(); refreshHeader(); }
void FlipperEditorV2::changeListenerCallback (ChangeBroadcaster*) { build(); }

String FlipperEditorV2::paramOf (Component* c) const
{
    for (; c != nullptr && c != this; c = c->getParentComponent())
    { if (auto* hp = dynamic_cast<help::Provider*> (c)) { const auto z = hp->helpKeyAt (c->getMouseXYRelative()); if (paramIndex.count (z)) return z; }
      const auto k = c->getProperties()["help"].toString(); if (k.isNotEmpty()) return paramIndex.count (k) ? k : String(); }
    return {};
}
int FlipperEditorV2::getControlParameterIndex (Component& c) { auto it = paramIndex.find (paramOf (&c)); return it != paramIndex.end() ? it->second : -1; }

void FlipperEditorV2::RightClick::mouseDown (const MouseEvent& e)
{ if (e.mods.isPopupMenu()) { const auto id = ed.paramOf (e.eventComponent); if (id.isNotEmpty()) ed.paramMenu (id, e.getScreenPosition()); } }

void FlipperEditorV2::paramMenu (const String& id, Point<int> pos)
{
    auto* prm = proc.state.getParameter (id); if (! prm) return;
    Knob* k = nullptr; for (auto* q : ctx.knobs) if (q->id == id && q->isShowing()) k = q;
    enum { edit = 1, reset, learn, lockIt, host = 1000, rem = 2000, addR = 3000 };
    PopupMenu m; m.setLookAndFeel (&lnf);
    m.addSectionHeader (ctx.nameOf (id) + String::fromUTF8 (" · ") + i18n::tr (prm->getCurrentValueAsText()));
    if (k && ! k->isStepped()) m.addItem (edit, i18n::pick ("Escribir valor...", "Type a value..."));
    m.addItem (reset, i18n::pick ("Volver al original  (", "Back to default  (") + i18n::tr (prm->getText (prm->getDefaultValue(), 64)) + ")");
    m.addSeparator();
    PopupMenu hm; if (auto* hc = getHostContext()) if (auto h = hc->getContextMenuForParameter (prm)) hm = h->getEquivalentPopupMenu();
    if (hm.getNumItems() > 0) m.addSubMenu ("Link to controller / DAW", hm);
    else m.addItem (PopupMenu::Item (i18n::pick ("Link to controller: movela y en FL, Tools > Last tweaked", "Link to controller: move it, then in FL, Tools > Last tweaked")).setEnabled (false));
    if (proc.mod->canModulate (id))
    {
        if (k && k->canLearn()) m.addItem (learn, i18n::pick ("Asignar a una macro", "Assign to a macro"));
        PopupMenu a; for (int s = 0; s < ModMatrix::numDragSources; ++s) a.addItem (addR + s, ModMatrix::sourceName (s), proc.mod->depthOf (s, id) == 0.0f);
        m.addSubMenu (i18n::pick ("Modular con", "Modulate with"), a);
        for (auto& r : proc.mod->routesFor (id)) m.addItem (rem + r.source, i18n::pick ("Quitar ", "Remove ") + ModMatrix::sourceName (r.source) + "  (" + String (roundToInt (r.depth * 100)) + "%)");
    }
    if (Context::canLock (id)) { m.addSeparator(); const bool own = ctx.locks.count ("p:" + id) > 0, by = ctx.isLocked (id) && ! own; m.addItem (lockIt, by ? i18n::pick ("Bloqueada desde LAB", "Locked from LAB") : i18n::pick ("Bloquear al generar", "Lock when generating"), ! by, own || by); }
    const auto help = help::tooltip (id).fromFirstOccurrenceOf ("\n", false, false);
    if (help.isNotEmpty()) { m.addSeparator(); m.addItem (5, i18n::pick ("¿Qué hace esto?", "What does this do?")); }
    SafePointer<Knob> sk (k);
    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea ({ pos.x, pos.y, 1, 1 }), [safe = SafePointer<FlipperEditorV2> (this), sk, id] (int r)
    {
        if (! safe || r == 0) return; auto& pr = safe->proc;
        if (r == edit && sk) sk->editValue();
        if (r == reset) { auto* q = pr.state.getParameter (id); pr.pushHistory(); q->beginChangeGesture(); q->setValueNotifyingHost (q->getDefaultValue()); q->endChangeGesture(); }
        if (r == learn) safe->ctx.setLearn (2, id);
        if (r == lockIt) safe->ctx.setLock ("p:" + id, safe->ctx.locks.count ("p:" + id) == 0);
        if (r == 5 && safe->tips) safe->tips->displayTip (Desktop::getMousePosition(), help::tooltip (id));
        if (r >= addR) { pr.pushHistory(); pr.mod->setRoute (r - addR, id, 0.25f); } else if (r >= rem) { pr.pushHistory(); pr.mod->removeRoute (r - rem, id); }
    });
}
