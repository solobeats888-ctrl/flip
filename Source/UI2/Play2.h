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
class MixChannel : public juce::Component, public help::Provider
{
public:
    MixChannel (Context&, int engine);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void mouseDoubleClick (const juce::MouseEvent&) override;
    juce::String helpKeyAt (juce::Point<int> p) override { return p.y > 179 ? "ui:engine_sound" : p.y > 104 && p.x < 27 ? "ui:solo" : (p.y > 84 && p.y < 102 && role != Role::none ? "ui:role" : ids::engineLevel (engine)); }
    void setOn (bool b) { if (b != on) { on = b; repaint(); } }
    void setMeter (float target);
    float level() const { return lv; }
    void setRole (Role r) { if (r != role) { role = r; repaint(); } }
    void setHeard (bool s, bool m, bool h) { if (s != solo || m != mute || h != heard) { solo = s; mute = m; heard = h; repaint(); } }
    std::function<void (int)> onFace; std::function<void()> onSoloMute;
    const int engine;
    static juce::Rectangle<float> soloBox() { return { 3, 106, 22, 20 }; }
    static juce::Rectangle<float> muteBox() { return { 3, 131, 22, 20 }; }
    static juce::Rectangle<float> pill() { return { 1, 181, 80, 19 }; }
    void setSound (const juce::String& s) { if (s != sound) { sound = s; repaint(); } }
    std::function<void (int)> onSounds;
    static juce::Rectangle<float> faceArea() { return { 9, 4, 64, 64 }; }
    static juce::Rectangle<float> slot() { return { 35, 106, 12, 54 }; }
    static juce::Rectangle<float> meterArea() { return { 60, 104, 6, 58 }; }
private:
    Context& ctx; juce::String sound; Role role = Role::none; bool solo = false, mute = false, heard = true;
    bool on = false; float lv = 0, meter = 0, d0 = 0; bool dragging = false;
    juce::ParameterAttachment att;
};

class PlayScreen : public juce::Component, private juce::Timer, private juce::AudioProcessorListener
{
public:
    explicit PlayScreen (Context&);
    ~PlayScreen() override { ctx.proc.removeListener (this); stopTimer(); }
    void nameSounds();                                  // que preset tiene puesto cada motor
    void soundMenu (int engine);                        // cambiar o guardar el sonido de un solo motor
    void putSound (int engine, const PresetManager::Preset&);
    void saveSound (int engine, const juce::String& name);
    void askName (int engine) { saver.ask (engine, {}); }
    juce::String soundOf (int e) const { return sounds[(size_t) e]; }
    void measureRoles();                                // que funcion cumple cada motor del sonido actual
    void waitForTest() { if (probe) probe->waitForTest(); }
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
    void audioProcessorParameterChanged (juce::AudioProcessor*, int, float) override { dirty.store (true); }
    void audioProcessorChanged (juce::AudioProcessor*, const ChangeDetails&) override {}
    void soloMute();
    struct SaveBox : juce::Component                    // nombre para guardar el sonido de un motor
    {
        SaveBox(); void paint (juce::Graphics&) override; void ask (int e, const juce::String& hint);
        int engine = 0; juce::TextEditor name; Btn ok, no; std::function<void (int, juce::String)> onSave;
    };
    void toggle (int e);
    void variations(); void generateMenu(); void saveFavorite();
    struct Hybrid : juce::Component { std::vector<std::pair<int, float>> parts; void paint (juce::Graphics&) override; };
    struct Label : juce::Component { juce::String t; Face f = Face::c600; float px = 11.5f; juce::Colour c = col::soft; Label() { setInterceptsMouseClicks (false, false); } void set (const juce::String& s) { if (s != t) { t = s; repaint(); } } void paint (juce::Graphics& g) override { g.setFont (font (f, px, 0.04f)); g.setColour (c); g.drawFittedText (t, getLocalBounds(), juce::Justification::centred, 1, 0.7f); } };
    Context& ctx; int engine = 0; bool wasOn = false;
    juce::Component clip, space;                        // recorte del tablero
    anim::AnimationLayer anim; BoardMarks marks;
    std::vector<std::unique_ptr<Knob>> knobs; Label charName; std::array<Label, 8> assigns;
    std::array<std::unique_ptr<MixChannel>, numEngines> mix; Hybrid hybrid;
    Btn teacher, gen, vari, fav, learn, clean; std::vector<std::unique_ptr<FxSwitch>> switches; std::unique_ptr<juce::ParameterAttachment> cleanAtt;
    std::array<juce::String, numEngines> sounds; SaveBox saver;
    std::unique_ptr<SoundProbe> probe; std::atomic<bool> dirty { true }; int quiet = 0; Snapshot measured;
};
}
