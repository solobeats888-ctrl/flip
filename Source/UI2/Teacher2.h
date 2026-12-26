#pragma once
#include "Kit.h"
#include "../Teach/Lessons.h"

namespace flipper::v2
{
/** Una leccion en marcha: las mismas recetas y reglas del MAESTRO, sin dibujo. */
class LessonRun
{
public:
    struct S { juce::String target, title, text; std::vector<teach::Cond> conds; };
    explicit LessonRun (Context& c) : ctx (c) {}
    void start (const teach::Lesson&, const std::vector<const teach::Modifier*>&);
    void stop();
    bool active() const noexcept { return lesson != nullptr; }
    const teach::Lesson* get() const noexcept { return lesson; }
    int index() const noexcept { return at; }
    int count() const noexcept { return (int) steps.size(); }
    const S& step() const { return steps[(size_t) at]; }
    juce::String title() const;
    void go (int delta);                          // pasado el final, termina
    void showMe();
    bool satisfied() const;
    juce::String status (bool& ok) const;
    std::function<void()> onChange;
private:
    bool met (const teach::Cond&) const;
    Context& ctx; const teach::Lesson* lesson = nullptr; std::vector<S> steps; int at = 0;
};

/** MAESTRO dentro de LAB: preguntar, elegir receta y ver en que paso vas. */
class TeacherPanel : public juce::Component
{
public:
    TeacherPanel (Context&, LessonRun&);
    void setEngine (int);
    void refresh();
    void ask();                                   // deja el cursor en el buscador
    void setQuery (const juce::String& q) { input.setText (q, false); search(); }
    const std::vector<const teach::Lesson*>& results() const { return list; }
    void pick (int row);
    std::function<void()> onGo;                   // VER LA PERILLA
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { if (hov >= 0) { hov = -1; repaint(); } }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    void search(); int rowAt (juce::Point<int>) const;
    Context& ctx; LessonRun& run; int engine = 0, first = 0, hov = -1;
    juce::TextEditor input; Btn prev, go, quit; std::vector<const teach::Lesson*> list; std::vector<const teach::Modifier*> mods;
};

/** Cartel del MAESTRO sobre JUGAR o DISENO: ilumina el control del paso y espera a que lo muevas. */
class Coach : public juce::Component, private juce::Timer
{
public:
    Coach (Context&, LessonRun&);
    ~Coach() override { stopTimer(); }
    std::function<juce::Rectangle<int>()> locate; // cambia de pantalla si hace falta y devuelve la zona
    void refresh();                               // paso nuevo
    juce::Rectangle<int> hole() const { return spot.toNearestInt(); }
    juce::Rectangle<int> cardArea() const { return card.toNearestInt(); }
    void paint (juce::Graphics&) override;
    bool hitTest (int, int) override;
    void visibilityChanged() override { if (isVisible()) startTimerHz (10); else stopTimer(); }
    void tickForTest() { timerCallback(); }
private:
    void timerCallback() override;
    Context& ctx; LessonRun& run; juce::Rectangle<float> spot, card; Btn prev, show, next, quit; juce::String line; bool ok = false, okAtEntry = false, wasOk = false; juce::uint32 okSince = 0;
};
/** Burbuja crema con texto: devuelve el alto que ocupa. */
float bubbleText (juce::Graphics*, juce::Rectangle<float>, const juce::String& head, const juce::String& title, const juce::String& body, float px, int maxLines = 99);
void bubble (juce::Graphics&, juce::Rectangle<float>, juce::Point<float> tip);
void portrait (juce::Graphics&, juce::Rectangle<float>, int engine);
void progress (juce::Graphics&, juce::Rectangle<float>, float);
juce::Rectangle<float> placeCard (juce::Rectangle<float> spot, float w, float h);      // al lado de la zona, sin taparla
void spotlight (juce::Graphics&, juce::Rectangle<float> spot, juce::Rectangle<float> card, float top);
}
