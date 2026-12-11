#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../Core/License.h"

namespace flipper
{
/** Boton simple con la estetica del tablero (placa de tinta con borde). */
class PlateButton : public juce::Button
{
public:
    PlateButton (const juce::String& text, juce::Colour fill, juce::Colour textColour)
        : juce::Button (text), fill (fill), textColour (textColour) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
    juce::Colour fill, textColour;
};

/**
    Ventana de activacion / prueba (en coordenadas del tablero, 1024 x 1536).
    - Durante la prueba: dias que quedan, SEGUIR PROBANDO y los campos para activar.
    - Terminada la prueba: tapa el plugin hasta que se ponga el mail y el serial de la compra.
*/
class LicenseOverlay : public juce::Component, private juce::Timer
{
public:
    LicenseOverlay();
    ~LicenseOverlay() override;

    void open();
    void close();
    bool isOpen() const { return isVisible(); }

    /** Se cerro (activado o SEGUIR PROBANDO). */
    std::function<void()> onClosed;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override {}   // no deja tocar el tablero de abajo

    /** Terminada la prueba no hay SEGUIR PROBANDO: la ventana es mas baja. */
    juce::Rectangle<int> boxArea() const { return { 152, 330, 720, state->canPlay() ? 820 : 726 }; }

private:
    void timerCallback() override;
    void tryActivate();
    void onlineResult (const juce::String& mail, const juce::String& serial, license::OnlineResult);
    void refreshTexts();

    juce::SharedResourcePointer<license::State> state;
    juce::TextEditor emailBox, serialBox;
    PlateButton activateButton, keepButton, buyButton;
    juce::String message;
    bool error = false, busy = false;
    bool wasExpired = false;
};

/** Cartelito "DEMO · QUEDAN N DIAS" arriba del tablero (abre la ventana de activacion). */
class DemoBadge : public juce::Component
{
public:
    DemoBadge();
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override { if (onClick) onClick(); }
    std::function<void()> onClick;
    void update();
private:
    juce::SharedResourcePointer<license::State> state;
    int shownDays = -1;
    bool shownActive = false;
};
}
