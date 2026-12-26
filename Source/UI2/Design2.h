#pragma once
#include "Kit.h"

namespace flipper::v2
{
/** Controles de un motor en DISENO. Dibuja su parte fija aparte (una sola vez). */
class EnginePage2 : public juce::Component
{
public:
    explicit EnginePage2 (Context& c) : ctx (c) { setInterceptsMouseClicks (false, true); setBounds (0, 0, 1280, 800); }
    virtual void drawStatic (juce::Graphics&) = 0;
    virtual void routesChanged() {}
    virtual void reveal (const juce::String&) {}                                     // muestra el control si esta en una solapa
    virtual juce::Rectangle<int> controlRect (const juce::String& id);               // zona del control en la pantalla (MAESTRO)
    virtual juce::Rectangle<float> moduleAt (juce::Point<float>) const { return {}; }  // modulo que contiene ese punto
    std::function<void()> onStatic;                                 // su parte fija cambio (hay que redibujarla)
    virtual juce::StringArray extraParams() const { return {}; }   // controles que no son perillas (para las pruebas)
protected:
    Knob& knob (const char* id, float x, float y, KnobStyle);
    Scope& scope (juce::Rectangle<float>);
    Context& ctx;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Scope>> scopes;
};
std::unique_ptr<EnginePage2> createKrokoPage (Context&);
std::unique_ptr<EnginePage2> createEnginePage2 (int engine, Context&);      // los otros ocho (Engines2.cpp)

// curvas compartidas: siempre calculadas con los valores reales del motor
enum class FilterType { ladder, lp2, bp2, hp2 };
using Bands = std::vector<std::tuple<float, float, juce::Colour>>;
void drawWave (juce::Graphics&, juce::Rectangle<float>, juce::Colour, const std::function<float (float)>&, float cycles = 2.0f);
void drawFilter (juce::Graphics&, juce::Rectangle<float>, juce::Colour, FilterType, float hz, float res, const Bands&);
void drawAdsr (juce::Graphics&, juce::Rectangle<float>, juce::Colour, float a, float d, float s, float r);
void scopeCap (juce::Graphics&, const juce::String&);
/** Recorrido de la modulacion sobre un filtro (bandas de color) y quien lo mueve. */
Bands filterBands (Context&, const juce::String& cutoffId, juce::String& caption);
juce::Image faceImage (int engine, bool dim, int px);
int realPx (juce::Graphics&, float size);

//============================================================================== dock de modulacion
class SourceChip : public juce::Component
{
public:
    SourceChip (int s) : source (s) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); getProperties().set ("help", "ui:mod_source"); }
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent& e) override { if (onDrag) onDrag (source, e); }
    void mouseUp (const juce::MouseEvent& e) override { if (onDrop) onDrop (source, e); }
    std::function<void (int, const juce::MouseEvent&)> onDrag, onDrop;
    const int source;
};

class RoutesList : public juce::Component
{
public:
    explicit RoutesList (Context& c) : ctx (c) {}
    void refresh();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    int rowAt (float y) const { return y < 24 ? -1 : (int) ((y - 24) / 23) + first; }
    Context& ctx; std::vector<ModMatrix::Route> routes; int first = 0, dragRow = -1; float d0 = 0;
};

class Dock : public juce::Component, private juce::Timer
{
public:
    static juce::Rectangle<float> area() { return { 16, 630, 1248, 158 }; }
    explicit Dock (Context&);
    ~Dock() override { stopTimer(); }
    void drawStatic (juce::Graphics&);
    void routesChanged();
    void learnChanged();
    void showMacros (bool);
    void setOpen (bool);
    bool isOpen() const { return open; }
    bool macrosShown() const { return macrosOn; }
    std::function<void()> onStaticChanged;
    std::array<std::unique_ptr<SourceChip>, 6> chips;
    void visibilityChanged() override { updateTimer(); }
    void updateTimer();
    void tickForTest() { timerCallback(); }

private:
    void timerCallback() override;
    void paintLfo (juce::Graphics&, juce::Rectangle<float>, int);
    Context& ctx;
    juce::Component sources, macros;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::array<std::unique_ptr<Scope>, 2> lfo;
    std::array<std::unique_ptr<Btn>, 4> sel;
    std::array<std::unique_ptr<juce::ParameterAttachment>, 4> selAtt;
    struct Counter : juce::Component { juce::String t; void paint (juce::Graphics&) override; };
    std::array<Counter, 6> counters;
    std::array<Counter, 8> assigns;
    std::vector<std::unique_ptr<FxSwitch>> switches;
    RoutesList routes;
    Btn tabSources, tabMacros, hide, learn;
    std::array<float, 2> phase { -1, -1 };
    bool macrosOn = false, open = true;
    double pulseT = 0;
};

//============================================================================== pantalla DISENO
class DesignScreen : public juce::Component
{
public:
    explicit DesignScreen (Context&);
    void setEngine (int);
    int getEngine() const { return engine; }
    void drawStatic (juce::Graphics&);
    void routesChanged();
    void learnChanged();
    void engineStates();
    std::function<void()> onStaticChanged, onBack;
    std::function<void (int)> onEngine;
    Dock dock;
    Knob* knobAt (juce::Point<int> screen);
    void paintOverChildren (juce::Graphics&) override;       // cable mientras se arrastra
    EnginePage2* page() { return pages[(size_t) engine].get(); }
    void dragTo (int source, juce::Point<float> from, juce::Point<float> to, bool drop);

private:
    struct Tab : juce::Component
    {
        int e = 0; bool on = false, sel = false; juce::Image face; std::function<void (int, bool)> onPick;
        void paint (juce::Graphics&) override;
        void mouseUp (const juce::MouseEvent& ev) override { if (! ev.mods.isPopupMenu() && onPick) onPick (e, false); }
        void mouseDoubleClick (const juce::MouseEvent&) override { if (onPick) onPick (e, true); }
    };
    struct LearnBar : juce::Component { juce::String t, b; std::function<void()> onButton; void paint (juce::Graphics&) override; void mouseUp (const juce::MouseEvent&) override { if (onButton) onButton(); } };
    void resetEngine();
    Context& ctx;
    int engine = 0;
    std::array<Tab, numEngines> tabs;
    std::array<std::unique_ptr<EnginePage2>, numEngines> pages;
    Btn power, reset, back;
    std::unique_ptr<juce::ButtonParameterAttachment> powerAtt;
    LearnBar learnBar;
    int dragSource = -1; juce::Point<float> dragA, dragB; Knob* target = nullptr;
};
}
