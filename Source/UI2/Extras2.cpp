#include "Extras2.h"
#include "Teacher2.h"
#include "../Help/Help.h"
#include "../Help/I18n.h"

namespace flipper::v2
{
using namespace juce;
static String u8 (const char* s) { return String::fromUTF8 (s); }
static String pk (const char* a, const char* b) { return i18n::pick (a, b); }
static const char* shopURL = "https://viszeversza.shop";
static const char* contactMail = "tmucontacto@gmail.com";

//============================================================================== textos del recorrido
std::vector<TourStep> tour2 (const String& screen)
{
    std::vector<TourStep> v; auto add = [&v] (const char* t, const char* a, const char* b, const char* c, const char* d) { v.push_back ({ t, u8 (a), u8 (b), u8 (c), u8 (d) }); };
    if (screen == "play")
    {
        add ("", "BIENVENIDO A FLIPPER", "Un sintetizador de nueve motores con forma de máquina de pinball. Te muestro dónde está cada cosa en un minuto. Podés salir cuando quieras y volver desde el botón ?.",
             "WELCOME TO FLIPPER", "A nine-engine synthesizer shaped like a pinball machine. Let me show you around in a minute. You can exit anytime and come back from the ? button.");
        add ("r:16,68,466,716", "LOS PERSONAJES SON LOS MOTORES", "Cada personaje es un sintetizador clásico. Un click lo elige y doble click lo enciende o lo apaga. La lamparita te dice cuáles suenan.",
             "THE CHARACTERS ARE THE ENGINES", "Each character is a classic synthesizer. One click selects it and a double click turns it on or off. The little lamp shows which ones are playing.");
        add ("r:494,78,330,232", "EL PERSONAJE ELEGIDO", "Qué motor es y si está encendido. Con PREGUNTALE le pedís un sonido y te enseña a armarlo paso a paso.",
             "THE SELECTED CHARACTER", "Which engine it is and whether it's on. With ASK you request a sound and it teaches you to build it step by step.");
        add ("r:836,78,190,232", "CHARACTER", "El color de todo el sonido, de LIMPIO a ROTO, sin cambiarle el volumen.", "CHARACTER", "The color of the whole sound, from CLEAN to BROKEN, without changing its volume.");
        add ("r:1038,78,226,232", "GENERAR, VARIACIONES, FAVORITO", "GENERAR crea un sonido nuevo (sin internet). VARIACIONES te da cuatro versiones del actual. FAVORITO lo guarda.",
             "GENERATE, VARIATIONS, FAVORITE", "GENERATE makes a new sound (no internet). VARIATIONS gives you four versions of the current one. FAVORITE saves it.");
        add ("r:494,324,770,256", "MEZCLA DE MOTORES", "Click en una cara para encenderla y el fader es su volumen. S deja solo ese motor y M lo calla. Abajo cambiás o guardás el sonido de un solo motor, sin tocar los demás.",
             "ENGINE MIX", "Click a face to turn it on; the fader is its volume. S solos that engine and M mutes it. Below, change or save the sound of a single engine without touching the others.");
        add ("r:494,594,770,190", "LAS OCHO MACROS", "Moldean todos los motores a la vez. ON y OFF sacan ese procesamiento sin perder el valor. SONIDO LIMPIO apaga los seis de una para comparar.",
             "THE EIGHT MACROS", "They shape every engine at once. ON and OFF take that processing out without losing its value. CLEAN SOUND turns all six off at once to compare.");
        add ("r:216,10,283,39", "JUGAR, DISEÑO Y LAB", "JUGAR es esta pantalla. DISEÑO muestra todos los controles del motor elegido. LAB tiene presets, generador, comparar y el MAESTRO.",
             "PLAY, DESIGN AND LAB", "PLAY is this screen. DESIGN shows every control of the selected engine. LAB has presets, the generator, compare and the TEACHER.");
        add ("r:1228,13,34,37", "AYUDA SIEMPRE A MANO", "Acá está el recorrido de cada pantalla y el tamaño de la ventana. Y pasando el mouse por cualquier control ves qué hace. Tocá una nota y empezá.",
             "HELP IS ALWAYS THERE", "Here you'll find the tour for each screen and the window size. Hovering any control also tells you what it does. Play a note and start.");
        return v;
    }
    if (screen == "lab")
    {
        add ("r:16,78,480,508", "PRESETS", "Buscá por nombre, uso o rasgo (corto, oscuro, voz...) y filtrá por categoría, familia o personaje. Un click lo carga y lo escuchás. Con SUMAR entra solo su motor y el resto sigue.",
             "PRESETS", "Search by name, use or trait (short, dark...) and filter by category, family or engine. One click loads and plays it. With ADD only its engine comes in and the rest stays.");
        add ("r:31,592,452,180", "EL SONIDO QUE TENÉS PUESTO", "Qué es, para qué sirve y cómo suena. Escuchalo sin teclado o guardalo como preset tuyo, con nombre, categoría y tags.",
             "THE CURRENT SOUND", "What it is, what it's for and what it sounds like. Listen without a keyboard or save it as your own preset, with name, category and tags.");
        add ("r:508,78,400,262", "GENERADOR", "Elegí CLÁSICO, ESTILO o HÍBRIDO y generá. MUTAR cambia un poco lo que tenés. Cada sonido tiene una semilla: el mismo número, con el mismo modo, trae el mismo sonido.",
             "GENERATOR", "Pick CLASSIC, STYLE or HYBRID and generate. MUTATE changes what you have a little. Every sound has a seed: the same number, in the same mode, brings back the same sound.");
        add ("r:508,346,400,346", "QUÉ CAMBIA Y QUÉ NO", "Elegí qué parte cambia al generar y bloqueá lo que ya te gusta: un motor, un grupo o, con click derecho, una sola perilla.",
             "WHAT CHANGES AND WHAT DOESN'T", "Pick which part changes when generating and lock what you already like: an engine, a group or, with a right-click, a single knob.");
        add ("r:920,78,344,160", "COMPARAR", "A y B son dos memorias para probar ideas. En los SNAPSHOTS guardás hasta tres versiones más, que quedan con el proyecto.",
             "COMPARE", "A and B are two slots to try ideas. SNAPSHOTS keep up to three more versions, saved with the project.");
        add ("r:920,252,344,196", "SOUND DNA", "FLIPPER mide una nota de prueba y te muestra cómo es el sonido. Sirve para comparar A con B: es una guía, no una medición de laboratorio.",
             "SOUND DNA", "FLIPPER measures a test note and shows what the sound is like. Use it to compare A with B: it's a guide, not a lab measurement.");
        add ("r:920,462,344,120", "HISTORIAL", "Los sonidos por los que pasaste. Click en un punto y volvés.", "HISTORY", "The sounds you went through. Click a dot to go back.");
        add ("r:920,596,344,188", "EL MAESTRO", "Escribí qué sonido querés, elegí una receta y te lleva perilla por perilla.", "THE TEACHER", "Type the sound you want, pick a recipe and it takes you knob by knob.");
        return v;
    }

    const int e = screen.getLastCharacters (1).getIntValue(); const auto& old = help::tour (screen);
    // los textos que siguen siendo ciertos salen del recorrido de siempre; los demas se reescriben
    auto keep = [&] (const char* t, size_t i) { if (i < old.size()) add (t, old[i].titleEs, old[i].textEs, old[i].titleEn, old[i].textEn); };
    switch (e)
    {
        case 0: keep ("m:minimoog_osc2_wave", 0); keep ("m:minimoog_mix1", 1); keep ("m:minimoog_cutoff", 2);
            add ("m:minimoog_f_decay,minimoog_a_decay", "CONTORNOS", "A la izquierda, cómo se mueve el filtro; a la derecha, cómo se mueve el volumen. Para un bajo con golpe: ataque corto, caída corta y sostén bajo en el filtro.",
                 "CONTOURS", "Left: how the filter moves; right: how the volume moves. For a punchy bass: short attack, short decay and low sustain on the filter."); break;
        case 1: keep ("m:prophet5_a_saw", 0); keep ("m:prophet5_b_semi", 1); keep ("m:prophet5_pm_env", 2); keep ("m:prophet5_cutoff", 3); keep ("m:prophet5_unison", 4); break;
        case 2: keep ("m:jupiter8_vco1_wave,jupiter8_vco2_wave", 0); 
            add ("c:jupiter8_cross,jupiter8_mix,jupiter8_sync", "CROSS MOD Y SYNC", "CROSS MOD hace que el VCO 2 module al VCO 1 (metálico). SYNC rasga. VCO 1 / 2 los mezcla.", "CROSS MOD AND SYNC", "CROSS MOD lets VCO 2 modulate VCO 1 (metallic). SYNC tears. VCO 1 / 2 blends them.");
            keep ("m:jupiter8_cutoff", 2); keep ("m:jupiter8_e1_decay,jupiter8_e2_decay", 3); keep ("m:arp_gate", 4); keep ("m:jupiter8_split", 5); break;
        case 3: keep ("m:juno_saw", 0); keep ("c:juno_saw,juno_pulse,juno_sub,juno_noise", 1); keep ("m:juno_cutoff", 2); keep ("m:juno_chorus", 3); keep ("m:arp_gate", 4); break;
        case 4: add ("m:cs80_l1_lpf,cs80_l2_lpf", "DOS CANALES", "El CS-80 tiene dos sintes completos en capa. Acá ves los dos a la vez: CANAL I arriba y CANAL II abajo.", "TWO CHANNELS", "The CS-80 has two full synths layered. Here you see both at once: CHANNEL I on top and CHANNEL II below.");
            keep ("m:cs80_l1_lpf", 1); keep ("m:cs80_balance", 2); keep ("m:cs80_at_bright", 3); keep ("m:cs80_ribbon", 4); break;
        case 5: add ("m:dx7_algorithm", "EL ALGORITMO", "Cómo se conectan los 6 operadores. Los de color son los que suenan; los oscuros los modulan y dan el brillo. Cambiá con las flechas y hacé click en un operador para editarlo.",
                     "THE ALGORITHM", "How the 6 operators connect. The coloured ones make the sound; the dark ones modulate them and add brightness. Change it with the arrows and click an operator to edit it.");
            add ("m:dx7_op1_level", "LOS SEIS OPERADORES", "Cada botón abre un operador para editarlo: SUENA es el que se escucha, MOD el que modula. Abajo, los seis niveles juntos para mezclar rápido.",
                 "THE SIX OPERATORS", "Each button opens an operator to edit it: SOUND is the one you hear, MOD the one that modulates. Below, all six levels together for quick mixing.");
            add ("m:dx7_op1_coarse", "RATIO", "En un operador que modula, el RATIO define el timbre (1 cálido, 2-3 brillante, 14 tine de piano). Su NIVEL, arriba, decide cuánto brillo agrega.",
                 "RATIO", "On an operator that modulates, RATIO sets the tone (1 warm, 2-3 bright, 14 piano tine). Its LEVEL, above, sets how much brightness it adds.");
            keep ("m:dx7_op1_decay", 3); break;
        case 6: keep ("m:m1_s1_wave", 0); keep ("m:m1_s2_wave", 1);
            add ("m:m1_cutoff", "FILTRO", "Filtro digital sin resonancia, como el original. Con VELOCITY, tocar fuerte suena más brillante.", "FILTER", "Digital filter without resonance, like the original. With VELOCITY, playing harder sounds brighter.");
            keep ("m:m1_fx_type", 3); break;
        case 7: keep ("m:arp2600_vco1_level,arp2600_vco3_level", 0); keep ("m:arp2600_cutoff", 1); keep ("m:arp2600_decay,arp2600_sh_rate", 2);
            add ("m:arp2600_c1_amt", "PATCH BAY", "Cuatro cables: arrastrá de una fuente a un destino y regulá la cantidad con su perilla. La cruz lo desenchufa. Probá S&H > FILTRO con resonancia alta.",
                 "PATCH BAY", "Four cables: drag from a source to a target and set the amount with its knob. The cross unplugs it. Try S&H > FILTER with high resonance."); break;
        default: keep ("m:vcs3_osc1_tune,vcs3_osc3_tune", 0); keep ("m:vcs3_env_decay", 1); keep ("m:vcs3_pin_33", 2); keep ("c:ui:joystick", 3); keep ("c:vcs3_reverb", 4); break;
    }
    add ("dock", "MODULACIÓN", "Igual en todos los motores: arrastrá MOD A-D o un LFO hasta una perilla para que la mueva. En RUTAS ACTIVAS ves qué mueve a qué.",
         "MODULATION", "Same for every engine: drag MOD A-D or an LFO onto a knob to make it move. ACTIVE ROUTES shows what moves what.");
    return v;
}

//============================================================================== recorrido
Tour2::Tour2 (Context&) : prev (pk ("ATRÁS", "BACK"), Btn::Look::small), next ("", Btn::Look::small), quit (pk ("SALIR", "EXIT"), Btn::Look::small)
{
    setBounds (0, 0, 1280, 800); setWantsKeyboardFocus (true); prev.icon = 2; next.icon = 6; next.lit = true;
    prev.onClick = [this] { go (-1); }; next.onClick = [this] { go (1); }; quit.onClick = [this] { close(); };
    for (auto* b : { &prev, &next, &quit }) { addAndMakeVisible (*b); b->setWantsKeyboardFocus (false); }
}
void Tour2::start (std::vector<TourStep> s, int e) { if (s.empty()) return; steps = std::move (s); at = 0; engine = e; setVisible (true); toFront (false); layout(); }
void Tour2::close() { setVisible (false); }
void Tour2::go (int d) { if (at + d >= count()) { close(); return; } at = jmax (0, at + d); layout(); }
bool Tour2::keyPressed (const KeyPress& k)
{
    if (k == KeyPress::escapeKey) close(); else if (k == KeyPress::rightKey || k == KeyPress::returnKey) go (1); else if (k == KeyPress::leftKey) go (-1); else return false;
    return true;
}
void Tour2::layout()
{
    spot = step().target.isEmpty() || ! locate ? Rectangle<float>() : locate (step().target).toFloat();
    const float W = 420, th = bubbleText (nullptr, { 0, 0, W - 140, 0 }, "x", pk (step().titleEs.toRawUTF8(), step().titleEn.toRawUTF8()), pk (step().textEs.toRawUTF8(), step().textEn.toRawUTF8()), 14.5f), H = jmax (th + 24, 110.0f) + 62;
    card = placeCard (spot, W, H); const int x = (int) card.getX() + 14, y = (int) card.getBottom() - 46;
    prev.setBounds (x, y, 84, 34); prev.setEnabled (at > 0); quit.setBounds (x + 92, y, 72, 34); next.setBounds ((int) card.getRight() - 134, y, 120, 34); next.setButtonText (at == count() - 1 ? pk ("TERMINAR", "FINISH") : pk ("SIGUIENTE", "NEXT")); repaint();
}
void Tour2::paint (Graphics& g)
{
    if (steps.empty()) return;
    spotlight (g, spot, card, 0); portrait (g, { card.getX() + 16, card.getY() + 16, 72, 92 }, engine);
    Rectangle<float> b (card.getX() + 104, card.getY() + 14, card.getWidth() - 116, card.getHeight() - 62); bubble (g, b, { b.getX() - 9, b.getY() + 32 });
    bubbleText (&g, b.reduced (12, 9), pk ("RECORRIDO · ", "TOUR · ") + String (at + 1) + pk (" DE ", " OF ") + String (count()), pk (step().titleEs.toRawUTF8(), step().titleEn.toRawUTF8()), pk (step().textEs.toRawUTF8(), step().textEn.toRawUTF8()), 14.5f);
    progress (g, { card.getX() + 14, card.getBottom() - 9, card.getWidth() - 28, 4 }, (float) (at + 1) / (float) count());
}

//============================================================================== licencia
License2::License2() : activate (pk ("ACTIVAR", "ACTIVATE"), Btn::Look::bigLit), buy (pk ("COMPRAR", "BUY"), Btn::Look::big), keep (pk ("SEGUIR PROBANDO", "KEEP TRYING"), Btn::Look::big)
{
    setBounds (0, 0, 1280, 800); setVisible (false); setWantsKeyboardFocus (true);
    for (auto* t : { &email, &code }) { t->setFont (font (Face::s500, 15)); t->setIndents (11, 0); t->setJustification (Justification::centredLeft); t->onReturnKey = [this] { tryActivate(); }; t->onEscapeKey = [this] { close(); }; addAndMakeVisible (*t); }
    code.setMultiLine (true, true); code.setReturnKeyStartsNewLine (false); code.setJustification (Justification::topLeft); code.setIndents (11, 9); code.setFont (font (Face::s500, 13));
    email.setTextToShowWhenEmpty (pk ("El mail con el que compraste", "The email you bought it with"), col::dim); code.setTextToShowWhenEmpty (pk ("Pegá acá el número de serie", "Paste your serial number here"), col::dim);
    activate.onClick = [this] { tryActivate(); }; keep.onClick = [this] { close(); }; buy.onClick = [] { URL (shopURL).launchInDefaultBrowser(); };
    for (auto* b : { &activate, &buy, &keep }) { b->px = 22; addAndMakeVisible (*b); }
}
void License2::open()
{
    state->refresh(); message = {}; error = false; refresh(); setVisible (true); toFront (false); startTimer (1000);
    MessageManager::callAsync ([s = SafePointer<License2> (this)] { if (s && s->isShowing()) s->email.grabKeyboardFocus(); });
}
void License2::close() { if (! state->canPlay()) return; stopTimer(); setVisible (false); if (onClosed) onClosed(); }
void License2::timerCallback() { if (ended != ! state->canPlay()) refresh(); }
void License2::refresh()
{
    ended = ! state->canPlay(); keep.setVisible (state->inTrial()); const int H = keep.isVisible() ? 474 : 428; box = Rectangle<int> (360, (800 - H) / 2, 560, H).toFloat();
    int y = (int) box.getY() + 180; email.setBounds (392, y, 496, 38); code.setBounds (392, y + 48, 496, 66); y += 160; activate.setBounds (392, y, 244, 50); buy.setBounds (644, y, 244, 50); keep.setBounds (392, y + 60, 496, 44); repaint();
}
void License2::tryActivate()
{
    if (busy) return; const auto mail = email.getText(), serial = code.getText();
    if (! license::verify (mail, serial)) { error = true; message = pk ("El mail y el serial no coinciden. Revisá que sea el mail de la compra.", "The email and serial don't match. Check it's the email you bought it with."); repaint(); return; }
    busy = true; error = false; message = pk ("Activando... (la primera vez necesita internet)", "Activating... (needs internet the first time)"); activate.setEnabled (false); repaint();
    Thread::launch ([s = SafePointer<License2> (this), mail, serial] { const auto r = license::activateOnline (mail, serial); MessageManager::callAsync ([s, mail, serial, r] { if (auto* me = s.getComponent()) me->result (mail, serial, r); }); });
}
void License2::result (const String& mail, const String& serial, license::OnlineResult r)
{
    busy = false; activate.setEnabled (true); using R = license::OnlineResult;
    if (r == R::ok && state->activate (mail, serial)) { error = false; message = {}; close(); return; }
    error = true;
    message = r == R::limit    ? pk ("Esta licencia ya se activó en el máximo de compus. Escribime si cambiaste de compu.", "This license is already active on the maximum number of computers. Write me if you changed computers.")
            : r == R::rejected ? pk ("Esta licencia no es válida. Escribime a ", "This license isn't valid. Write me at ") + contactMail
                               : pk ("No me pude conectar. Revisá tu internet y tocá ACTIVAR de nuevo.", "Couldn't connect. Check your internet and press ACTIVATE again.");
    repaint();
}
void License2::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (0.78f)); g.setColour (Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (box.translated (0, 8).expanded (3), 12);
    const bool act = state->isActive(); const int d = state->daysLeft();
    module (g, box, pk ("LICENCIA", "LICENSE"));
    const float x = box.getX() + 32, w = box.getWidth() - 64, y = box.getY(); const String t = act ? pk ("FLIPPER ACTIVADO", "FLIPPER ACTIVATED") : ended ? pk ("SE TERMINÓ LA PRUEBA", "YOUR TRIAL IS OVER") : pk ("FLIPPER · MODO PRUEBA", "FLIPPER · TRIAL MODE");
    v2::text (g, t, { x, y + 26, w, 48 }, Face::bebas, 42, col::mustardHi, Justification::centred, 0.03f);
    if (! ended) v2::text (g, act ? state->getEmail().toUpperCase() : (d == 1 ? pk ("QUEDA 1 DÍA", "1 DAY LEFT") : pk ("QUEDAN ", "") + String (d) + pk (" DÍAS", " DAYS LEFT")), { x, y + 74, w, 28 }, Face::c700, 21, col::cream, Justification::centred, 0.04f);
    AttributedString a; a.setJustification (Justification::centred); a.setWordWrap (AttributedString::byWord);
    a.append (ended ? pk ("Pasaron los 7 días. Para seguir usando FLIPPER, activalo con el mail de la compra y tu número de serie. Tus proyectos y presets quedan como estaban.", "Your 7 days are up. To keep using FLIPPER, activate it with the email you bought it with and your serial number. Your projects and presets stay as they were.")
                    : pk ("FLIPPER funciona completo durante 7 días. Si ya lo compraste, activalo con tu mail y tu número de serie (una sola vez por compu).", "FLIPPER works fully for 7 days. If you already bought it, activate it with your email and serial number (once per computer)."), font (Face::s500, 15), col::cream);
    TextLayout l; l.createLayout (a, w); const float top = ended ? y + 80 : y + 108; l.draw (g, Rectangle<float> (x, top + (y + 170 - top - l.getHeight()) * 0.5f, w, l.getHeight() + 2));
    g.setFont (font (Face::s500, 13)); g.setColour (error ? Colour (0xffff7a5a) : col::soft);
    g.drawFittedText (message.isNotEmpty() ? message : String (shopURL).fromFirstOccurrenceOf ("//", false, false) + u8 ("  ·  ") + contactMail, Rectangle<float> (x, (float) code.getBottom() + 6, w, 36).toNearestInt(), Justification::centred, 2);
}

bool DemoTag::update() { const bool a = state->isActive(); const int d = state->canPlay() ? state->daysLeft() : 0; if (a == active && d == days) return false; active = a; days = d; repaint(); return true; }
void DemoTag::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (0.5f); const bool over = days <= 0; g.setColour (over ? Colour (0xffa3201a) : Colour (0xff120c08)); g.fillRoundedRectangle (b, 5); g.setColour (over ? col::cream : col::mustard); g.drawRoundedRectangle (b, 5, 1.2f);
    v2::text (g, over ? pk ("ACTIVAR", "ACTIVATE") : u8 ("DEMO · ") + (days == 1 ? pk ("1 DÍA", "1 DAY") : String (days) + pk (" DÍAS", " DAYS")), b, Face::c700, 14, over ? col::cream : col::mustardHi, Justification::centred, 0.05f);
}
}
