#include "Editor2.h"
#include "../Help/I18n.h"
#include "../Help/Help.h"
#include "../UI/Theme.h"

using namespace juce;
using namespace flipper;
using namespace flipper::v2;
static const Identifier v2Width { "v2Width" }, presetName { "presetName" };

void FlipperEditorV2::Lcd::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setGradientFill (ColourGradient::vertical (Colour (0xff0b0f08), 0, Colour (0xff141a0e), b.getBottom())); g.fillRoundedRectangle (b, 5);
    g.setColour (Colour (0xff2c3520)); g.drawRoundedRectangle (b.reduced (0.5f), 5, 1);
    g.setColour (Colour (0xff9bb860)); const float cy = b.getCentreY();
    g.fillPath (arrow ({ 15, cy - 6, 11, 12 }, 0));
    const float w = jmin (textW (name.toUpperCase(), Face::c700, 17, 0.05f) + 4, b.getWidth() - 220);
    v2::text (g, name.toUpperCase(), { 42, 0, w, b.getHeight() }, Face::c700, 17, Colour (0xffd6f08a), Justification::centredLeft, 0.05f);
    g.setColour (Colour (0xff9bb860)); g.fillPath (arrow ({ 42 + w + 14, cy - 6, 11, 12 }, 1));
    g.setFont (font (Face::c600, 12, 0.06f)); g.setColour (col::scopeText);
    g.drawFittedText (meta, Rectangle<float> (42 + w + 36, 0, b.getWidth() - 42 - w - 36 - 34, b.getHeight()).toNearestInt(), Justification::centredRight, 1, 0.7f);
    g.setColour (fav ? col::mustard : Colour (0xff3f4a2a)); g.fillPath (star ({ b.getRight() - 18, cy }, 7.5f));
}
void FlipperEditorV2::Lcd::mouseUp (const MouseEvent& e)
{
    const float w = jmin (textW (name.toUpperCase(), Face::c700, 17, 0.05f) + 4, (float) getWidth() - 220);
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
}

FlipperEditorV2::~FlipperEditorV2()
{
    cancelPendingUpdate(); proc.mod->onRoutesChanged = nullptr;
    for (int e = 0; e < numEngines; ++e) proc.state.removeParameterListener (ids::engineOn (e), this);
    i18n::changes().removeChangeListener (this); root.removeMouseListener (&rightClick);
    if (tips) tips->setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void FlipperEditorV2::build()
{
    root.removeAllChildren(); btns.clear(); play = nullptr; design = nullptr; ctx.learn = 0;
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
        proc.presets.rescan(); refreshHeader();
    };
    slotA = add ("A", Btn::Look::small, { 978, 13, 33, 37 }, "ui:ab"); slotB = add ("B", Btn::Look::small, { 1015, 13, 34, 37 }, "ui:ab");
    slotA->onClick = [this] { proc.switchAB (0); refreshHeader(); }; slotB->onClick = [this] { proc.switchAB (1); refreshHeader(); };
    auto* un = add ("", Btn::Look::small, { 1063, 13, 34, 37 }, "ui:undo"); un->icon = 0; un->onClick = [this] { proc.undo(); };
    auto* re = add ("", Btn::Look::small, { 1101, 13, 34, 37 }, "ui:redo"); re->icon = 1; re->onClick = [this] { proc.redo(); };
    langEs = add ("ES", Btn::Look::small, { 1149, 13, 35, 37 }, "ui:language"); langEn = add ("EN", Btn::Look::small, { 1188, 13, 36, 37 }, "ui:language");
    langEs->onClick = [] { i18n::setLanguage (i18n::Lang::es); }; langEn->onClick = [] { i18n::setLanguage (i18n::Lang::en); };
    auto* q = add ("?", Btn::Look::small, { 1228, 13, 34, 37 }, "ui:help"); q->px = 18; q->onClick = [this] { scaleMenu(); };

    design = std::make_unique<DesignScreen> (ctx); root.addChildComponent (*design);
    design->onStaticChanged = [this] { fixed.invalidate(); };
    design->onEngine = [this] (int e) { selectEngine (e); }; design->onBack = [this] { setMode (UiMode::play); };
    design->setEngine (jlimit (0, numEngines - 1, (int) proc.state.state.getProperty (ids::selectedEngine, 0)));
    play = std::make_unique<PlayScreen> (ctx); root.addChildComponent (*play);
    play->onStaticChanged = [this] { if (current == UiMode::play) fixed.invalidate(); };
    play->onEngine = [this] (int e) { selectEngine (e); };
    play->onTeacher = [this] { setMode (UiMode::lab); };
    play->onSoundChanged = [this] { refreshHeader(); };
    play->setEngine (design->getEngine());
    proc.presets.rescan(); setMode (current); refreshHeader();
}

void FlipperEditorV2::setMode (UiMode m)
{
    current = m; proc.state.state.setProperty (ids::uiMode, (int) m, nullptr);
    if (m != UiMode::design && ctx.learn != 0) ctx.setLearn (0);
    for (int i = 0; i < 3; ++i) mode[i]->setToggleState (i == (int) m, dontSendNotification);
    design->setVisible (m == UiMode::design); play->setVisible (m == UiMode::play); design->dock.updateTimer();
    fixed.invalidate();
}
void FlipperEditorV2::selectEngine (int e) { proc.state.state.setProperty (ids::selectedEngine, e, nullptr); design->setEngine (e); play->setEngine (e); }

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
    module (g, { 16, 78, 1248, 706 }, "LAB");
    v2::text (g, i18n::pick ("Esta pantalla es un paso siguiente de la V2.", "This screen is a later V2 step."), { 16, 400, 1248, 30 }, Face::s500, 16, col::cream2, Justification::centred, 0);
}

void FlipperEditorV2::resized()
{
    root.setTransform (AffineTransform::scale ((float) getWidth() / (float) W));
    proc.state.state.setProperty (v2Width, getWidth(), nullptr);
}
void FlipperEditorV2::setScalePercent (int pc) { setSize (W * pc / 100, H * pc / 100); }

void FlipperEditorV2::scaleMenu()
{
    PopupMenu m; m.setLookAndFeel (&lnf); m.addSectionHeader (i18n::pick ("TAMAÑO DE LA VENTANA", "WINDOW SIZE"));
    for (int pc : { 100, 125, 150 }) m.addItem (pc, String (pc) + "%  (" + String (W * pc / 100) + " x " + String (H * pc / 100) + ")", true, getWidth() == W * pc / 100);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (btns.back().get()), [safe = SafePointer<FlipperEditorV2> (this)] (int r) { if (safe && r > 0) safe->setScalePercent (r); });
}

void FlipperEditorV2::stepPreset (int d)
{
    const auto& all = proc.presets.all(); if (all.empty()) return;
    int i = -1; for (int k = 0; k < (int) all.size(); ++k) if (all[(size_t) k].name == lcd.name) i = k;
    i = i < 0 ? 0 : (i + d + (int) all.size()) % (int) all.size();
    proc.applyWithHistory (all[(size_t) i].values);
    proc.state.state.setProperty (presetName, all[(size_t) i].name, nullptr); refreshHeader();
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
    enum { edit = 1, reset, learn, host = 1000, rem = 2000, addR = 3000 };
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
    const auto help = help::tooltip (id).fromFirstOccurrenceOf ("\n", false, false);
    if (help.isNotEmpty()) { m.addSeparator(); m.addItem (5, i18n::pick ("¿Qué hace esto?", "What does this do?")); }
    SafePointer<Knob> sk (k);
    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea ({ pos.x, pos.y, 1, 1 }), [safe = SafePointer<FlipperEditorV2> (this), sk, id] (int r)
    {
        if (! safe || r == 0) return; auto& pr = safe->proc;
        if (r == edit && sk) sk->editValue();
        if (r == reset) { auto* q = pr.state.getParameter (id); pr.pushHistory(); q->beginChangeGesture(); q->setValueNotifyingHost (q->getDefaultValue()); q->endChangeGesture(); }
        if (r == learn) safe->ctx.setLearn (2, id);
        if (r == 5 && safe->tips) safe->tips->displayTip (Desktop::getMousePosition(), help::tooltip (id));
        if (r >= addR) { pr.pushHistory(); pr.mod->setRoute (r - addR, id, 0.25f); } else if (r >= rem) { pr.pushHistory(); pr.mod->removeRoute (r - rem, id); }
    });
}
