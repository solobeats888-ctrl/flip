#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "../PluginProcessor.h"
#include "../Core/LayerAnalysis.h"

/**
    FLIPPER V2: piezas de interfaz (lienzo logico de 1280 x 800, todo vectorial).
    Nada de esto toca el sonido. Reglas de rendimiento:
      - lo fijo se dibuja una vez (StaticLayer) y despues solo se copia;
      - cada control se repinta solo cuando cambia su valor;
      - los timers son locales, lentos, y solo corren si hay algo que se mueve y se ve.
*/
namespace flipper::v2
{
namespace col
{
    using C = juce::Colour;
    inline const C black { 0xff120d0a }, ink { 0xff1c120b }, orange { 0xffe0701e }, mustard { 0xfff0b02a }, mustardHi { 0xffffd25a },
                   cream { 0xffeedcb6 }, cream2 { 0xffb9a888 }, dim { 0xff8d7c60 }, soft { 0xffa8946e }, faint { 0xff6d5c44 },
                   line { 0xff3a2a18 }, scopeText { 0xff7f9a52 };
}

enum class Face { bebas, c600, c700, s500, s600 };
/** Tamano en px de la maqueta (cuerpo de la letra) y espaciado en em. */
juce::Font font (Face, float px, float tracking = 0.0f);
void text (juce::Graphics&, const juce::String&, juce::Rectangle<float>, Face, float px, juce::Colour,
           juce::Justification = juce::Justification::centred, float tracking = 0.05f);
float textW (const juce::String&, Face, float px, float tracking = 0.05f);

void module (juce::Graphics&, juce::Rectangle<float>, const juce::String& title);
void inset (juce::Graphics&, juce::Rectangle<float>, float radius = 7.0f);          // hueco oscuro (fuentes del dock)
void scopeFrame (juce::Graphics&, juce::Rectangle<float>);
void glowPath (juce::Graphics&, const juce::Path&, juce::Colour, float width);
void screenBackground (juce::Graphics&);                                             // fondo + rieles
juce::Colour accentOf (int engine);
juce::Path arrow (juce::Rectangle<float>, int dir);                                  // 0 izq, 1 der, 2 abajo
juce::Path star (juce::Point<float> c, float r);

enum class Wave { triangle, sharktooth, saw, square, wide, narrow, sine };
/** Achica una imagen promediando area (sin dientes), al tamano real de pantalla. */
juce::Image shrink (const juce::Image&, int w, int h);
/** Si se ve dentro del editor (todos sus padres visibles). */
bool onScreen (const juce::Component&);

float waveAt (int wave, float phase);                                               // las mismas formas del motor
juce::Path waveGlyph (int wave, juce::Rectangle<float>);

//============================================================================== contexto compartido
struct Knob;
struct Context
{
    explicit Context (FlipperProcessor& p) : proc (p) {}
    FlipperProcessor& proc;
    std::vector<Knob*> knobs;                     // perillas vivas (se anotan solas)
    std::map<juce::String, juce::String> names;   // nombre corto de cada parametro para RUTAS y MACROS

    // MACRO LEARN: 0 apagado, 1 elegir perilla, 2 elegir macro
    int learn = 0;
    juce::String learnParam;
    std::function<void()> onLearnChanged, onLevels;
    void setLearn (int step, const juce::String& param = {});
    void assignMacro (int macro);
    void knobTapped (Knob&);

    juce::String nameOf (const juce::String& id) const;

    // HISTORIAL: act() anota lo que estabas editando, hace la accion y anota el resultado
    void act (juce::juce_wchar kind, const juce::String& title, const std::function<void()>& what, const std::function<juce::String()>& sub = {}, const juce::String& newName = {});
    void syncTimeline();                          // si el sonido cambio a mano, lo anota como EDITADO
    std::function<void()> audition;               // toca un ejemplo del sonido recien puesto (si no estas tocando vos)
    std::function<void()> onSound;                // cambio el sonido entero (cabecera, LAB)

    // BLOQUEOS al generar
    bool isLocked (const juce::String& id) const { return SoundGenerator::isLocked (id, locks); }
    void setLock (const juce::String& lockId, bool);
    void refreshLocks();
    static bool canLock (const juce::String& id) { return id == ids::character || id.startsWith ("macro_") || SoundGenerator::groupOf (id).isNotEmpty(); }
    std::set<juce::String> locks;

    std::array<Role, numEngines> roles {};        // funcion de cada motor encendido (medida, o la del hibrido de fabrica)
    juce::String rolesText() const;               // una letra por motor encendido, para guardar con el preset
};
inline const juce::Identifier presetName { "presetName" };

//============================================================================== capa fija
/** Dibuja su contenido una sola vez por escala y despues solo copia la zona pedida. */
class StaticLayer : public juce::Component
{
public:
    StaticLayer() { setOpaque (true); setInterceptsMouseClicks (false, false); }
    std::function<void (juce::Graphics&)> draw;
    void invalidate() { valid = false; repaint(); }
    void paint (juce::Graphics&) override;
private:
    juce::Image cache; float scale = 0; bool valid = false;
};

//============================================================================== perilla
struct KnobStyle
{
    float size = 54;
    juce::String label, shortName;
    bool showLabel = true, bipolar = false, gold = false;
    juce::Colour accent { 0xff8fae3a };
    juce::StringArray ring;        // selector por pasos: textos alrededor
    bool waveRing = false;         // selector por pasos: formas de onda alrededor
    float labelPx = 12.5f, valuePx = 14.0f;
    bool showValue = true;
    int macro = -1;                // 0..7: es una macro (destino de MACRO LEARN)
};

struct Knob : public juce::Component
{
    Knob (Context&, const juce::String& paramId, KnobStyle);
    ~Knob() override;

    /** x = centro, y = borde de arriba de la perilla (como en la maqueta). */
    void place (float x, float y);
    juce::Rectangle<float> face() const;          // la perilla en coordenadas del padre
    float value() const noexcept { return v; }
    juce::String valueText() const;
    bool isStepped() const noexcept { return steps > 0; }
    bool canLearn() const;

    void setRoutes();                             // relee las modulaciones de este parametro
    void animate();                               // mueve los puntos de modulacion (lo llama el timer del dock)
    bool isModulated() const noexcept { return ! routes.empty(); }

    void paint (juce::Graphics&) override;
    bool hitTest (int, int) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void editValue();
    void resetValue();

    std::function<void()> onChange;
    const juce::String id;
    KnobStyle style;
    bool dropTarget = false; juce::Colour dropColour;
    float pulse = 0.0f;                           // brillo de MACRO LEARN
    bool locked = false;                          // candado: no cambia al generar

private:
    juce::Rectangle<float> local() const;
    juce::Rectangle<float> valueArea() const;
    float dotPos (const ModMatrix::Route&) const;
    void setFromText (const juce::String&);
    void setNorm (float, bool gesture);

    Context& ctx;
    juce::RangedAudioParameter& param;
    float v = 0; int steps = 0, intSteps = 0;
    std::vector<ModMatrix::Route> routes;
    std::vector<float> dots;
    float dragStart = 0, dragV = 0, lastY = 0; bool dragging = false, moved = false;
    std::unique_ptr<juce::TextEditor> editor;
    juce::ParameterAttachment attachment;
};

//============================================================================== botones y pantallitas
juce::Path padlock (juce::Rectangle<float>);

struct Btn : public juce::Button
{
    enum class Look { small, big, bigLit, tab, mode, swtch, sel };
    Btn (const juce::String& t, Look l) : juce::Button (t), look (l) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paintButton (juce::Graphics&, bool, bool) override;
    std::function<void()> onMenu;                 // click derecho
    void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu() && onMenu) onMenu(); else juce::Button::mouseDown (e); }
    Look look; bool lit = false; float px = 13.0f; int icon = -1; juce::Colour accent { 0xff8fae3a };  // icon: 0 deshacer, 1 rehacer, 2 volver, 3 play, 4 stop, 5 dado, 6 siguiente
};

/** Pantalla verde: se dibuja sola y solo cuando le avisan que algo cambio. */
struct Scope : public juce::Component
{
    std::function<void (juce::Graphics&, juce::Rectangle<float>)> draw;
    Scope() { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override { auto b = getLocalBounds().toFloat(); scopeFrame (g, b); if (draw) draw (g, b); }
};

/** ON/OFF de un procesamiento general. Apagado, su perilla se atenua pero conserva el valor. */
struct FxSwitch : public juce::Component
{
    FxSwitch (Context&, int fx, juce::Component& knob);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    bool on() const { return v; }
private:
    void update(); Context& ctx; const int fx; juce::Component& knob; bool v = true, clean = false; juce::ParameterAttachment att, bypass;
};

struct Bar : public juce::Component          // barra de aporte del mezclador
{
    float v = 0; juce::Colour c;
    Bar() { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;
};
}
