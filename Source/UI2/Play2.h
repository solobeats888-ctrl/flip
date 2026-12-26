#pragma once
#include "Design2.h"
#include "../Anim/AnimationLayer.h"
#include "../Help/Help.h"

namespace flipper::v2
{
/** Zonas de los personajes sobre el tablero original (coordenadas del arte: 1024 x 1536). */
class BoardMarks : public juce::Component, public help::Provider
{
public:
    explicit BoardMarks (Context& c) : ctx (c) {}
    std::function<void (int)> onPick, onToggle;
    void setStates (int selected, const std::array<bool, numEngines>& on);
    void paint (juce::Graphics&) override;
    bool hitTest (int x, int y) override { return at ({ (float) x, (float) y }) >= 0; }
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover (-1); }
    void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && onPick) onPick (at (e.position)); }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (onToggle) onToggle (at (e.position)); }
    juce::String helpKeyAt (juce::Point<int> p) override { const int e = at (p.toFloat()); return e >= 0 ? "ui:character_" + juce::String (e) : juce::String(); }
    static juce::Rectangle<float> zone (int e);
private:
    int at (juce::Point<float>) const; void hover (int);
    juce::Rectangle<int> dirty (int e) const { return zone (e).expanded (44).getSmallestIntegerContainer(); }
    Context& ctx; int sel = 0, hov = -1; std::array<bool, numEngines> on {};
};

/** Canal de la mezcla: cara (encender), fader (nivel) y vumetro con el audio real del motor. */
class MixChannel : public juce::Component
{
public:
    MixChannel (Context&, int engine);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void mouseDoubleClick (const juce::MouseEvent&) override;
    void setOn (bool b) { if (b != on) { on = b; repaint(); } }
    void setMeter (float target);
    float level() const { return lv; }
    std::function<void (int)> onFace;
    const int engine;
    static juce::Rectangle<float> faceArea() { return { 9, 4, 64, 64 }; }
    static juce::Rectangle<float> slot() { return { 35, 94, 12, 84 }; }
    static juce::Rectangle<float> meterArea() { return { 60, 92, 6, 88 }; }
private:
    Context& ctx; bool on = false; float lv = 0, meter = 0, d0 = 0; bool dragging = false;
    juce::ParameterAttachment att;
};

class PlayScreen : public juce::Component, private juce::Timer
{
public:
    explicit PlayScreen (Context&);
    ~PlayScreen() override { stopTimer(); }
    void drawStatic (juce::Graphics&);
    void setEngine (int);
    void engineStates();
    void routesChanged();
    void visibilityChanged() override;
    void tickForTest() { timerCallback(); }
    anim::AnimationLayer& animations() { return anim; }
    std::function<void()> onStaticChanged, onTeacher, onSoundChanged;
    std::function<void (int)> onEngine;
    static juce::Rectangle<int> boardArea() { return { 16, 68, 466, 716 }; }
private:
    void timerCallback() override;                      // solo vumetros, 12 por segundo
    void toggle (int e);
    void variations(); void generateMenu(); void saveFavorite();
    struct Hybrid : juce::Component { std::vector<std::pair<int, float>> parts; void paint (juce::Graphics&) override; };
    struct Label : juce::Component { juce::String t; Face f = Face::c600; float px = 11.5f; juce::Colour c = col::soft; Label() { setInterceptsMouseClicks (false, false); } void set (const juce::String& s) { if (s != t) { t = s; repaint(); } } void paint (juce::Graphics& g) override { g.setFont (font (f, px, 0.04f)); g.setColour (c); g.drawFittedText (t, getLocalBounds(), juce::Justification::centred, 1, 0.7f); } };
    Context& ctx; int engine = 0; bool wasOn = false;
    juce::Component clip, space;                        // recorte del tablero
    anim::AnimationLayer anim; BoardMarks marks;
    std::vector<std::unique_ptr<Knob>> knobs; Label charName; std::array<Label, 8> assigns;
    std::array<std::unique_ptr<MixChannel>, numEngines> mix; Hybrid hybrid;
    Btn teacher, gen, vari, fav, learn;
};
}
