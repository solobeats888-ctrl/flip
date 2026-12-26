#pragma once
#include "Kit.h"
#include "../Core/License.h"

namespace flipper::v2
{
/** Paso del recorrido V2. target: "" = centro, "r:x,y,w,h", "m:id,id" = modulos, "c:id,id" = controles, "dock". */
struct TourStep { juce::String target, titleEs, textEs, titleEn, textEn; };
std::vector<TourStep> tour2 (const juce::String& screen);     // "play", "lab", "design0" .. "design8"

/** Recorrido guiado: oscurece, ilumina una zona y la explica. */
class Tour2 : public juce::Component
{
public:
    explicit Tour2 (Context&);
    std::function<juce::Rectangle<int> (const juce::String&)> locate;
    void start (std::vector<TourStep>, int engine);
    void close();
    void go (int delta);
    int index() const { return at; }
    int count() const { return (int) steps.size(); }
    const TourStep& step() const { return steps[(size_t) at]; }
    juce::Rectangle<float> hole() const { return spot; }
    juce::Rectangle<float> cardArea() const { return card; }
    void paint (juce::Graphics&) override;
    bool keyPressed (const juce::KeyPress&) override;
private:
    void layout();
    std::vector<TourStep> steps; int at = 0, engine = 0; juce::Rectangle<float> spot, card; Btn prev, next, quit;
};

/** Ventana de prueba / activacion. Misma logica de siempre: 7 dias, mail + serial, una vez por compu. */
class License2 : public juce::Component, private juce::Timer
{
public:
    License2();
    ~License2() override { stopTimer(); }
    void open();
    void close();                                 // con la prueba terminada no se puede cerrar
    std::function<void()> onClosed;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override {}
    bool canKeepTrying() const { return keep.isVisible(); }
    void tryForTest (const juce::String& mail, const juce::String& serial) { email.setText (mail, false); code.setText (serial, false); tryActivate(); }
    const juce::String& text() const { return message; }
private:
    void timerCallback() override; void refresh(); void tryActivate(); void result (const juce::String&, const juce::String&, license::OnlineResult);
    juce::SharedResourcePointer<license::State> state; juce::TextEditor email, code; Btn activate, buy, keep; juce::Rectangle<float> box; juce::String message; bool error = false, busy = false, ended = false;
};

/** Cartelito "DEMO · N DIAS" de la cabecera. */
class DemoTag : public juce::Component
{
public:
    DemoTag() { setMouseCursor (juce::MouseCursor::PointingHandCursor); getProperties().set ("help", "ui:demo"); }
    bool update();                                // devuelve true si cambio algo
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent& e) override { if (onClick && ! e.mods.isPopupMenu()) onClick(); }
    std::function<void()> onClick;
private:
    juce::SharedResourcePointer<license::State> state; int days = -1; bool active = false;
};
}
