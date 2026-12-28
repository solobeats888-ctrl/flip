#pragma once
#include "Design2.h"
#include "Teacher2.h"
#include "../Core/SoundProbe.h"

namespace flipper::v2
{
/** LAB: presets, generador, comparar, SOUND DNA medido, historial y MAESTRO. */
class LabScreen : public juce::Component, private juce::ListBoxModel, private juce::Timer, private juce::AudioProcessorListener
{
public:
    LabScreen (Context&, LessonRun&);
    ~LabScreen() override;
    void drawStatic (juce::Graphics&);
    void refresh();                               // al mostrarse o cuando cambio el sonido
    void setEngine (int);
    void visibilityChanged() override;
    TeacherPanel teacher;

    // para pruebas y capturas
    void setSearch (const juce::String& s) { search.setText (s, false); applyFilters(); }
    void setCategory (int); void setFamily (int); const PresetManager::Preset* current() const; void toggleFace (int); void showSave (bool);
    int rows() const { return (int) filtered.size(); }
    void clickRow (int row, int x); void setAdding (bool); void setSaveEngine (int e);
    const juce::String& status() const { return message; }
    bool measured() const { return dna[0].have && ! probe.isBusy(); }
    void waitForTest() { probe.waitForTest(); }
    void tickForTest() { timerCallback(); }
    const SoundDna& currentDna() const { return dna[0].d; }
    void saveSnap (int); void loadSnap (int); void clearSnap (int);

private:
    struct Pill : juce::Button                    // opcion redondeada, bloqueo o solapa
    {
        enum class Kind { chip, lock, seg, face };
        Pill (Kind k, const juce::String& t, int f = -1) : juce::Button (t), kind (k), faceOf (f) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
        void paintButton (juce::Graphics&, bool, bool) override; Kind kind; int faceOf;
    };
    struct Slide : juce::Component { float v = 0.35f; std::function<void (float)> onMove; void paint (juce::Graphics&) override; void set (const juce::MouseEvent&); void mouseDown (const juce::MouseEvent& e) override { set (e); } void mouseDrag (const juce::MouseEvent& e) override { set (e); } };
    struct Snap : juce::Component { int i = 0; bool full = false, sel = false; juce::String name; std::function<void (int, bool)> onClick; void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent& e) override { if (onClick) onClick (i, e.mods.isPopupMenu()); } };
    struct Painted : juce::Component { std::function<void (juce::Graphics&)> draw; std::function<void (juce::Point<float>)> click; std::function<void (float)> wheel; void paint (juce::Graphics& g) override { if (draw) draw (g); } void mouseDown (const juce::MouseEvent& e) override { if (click && ! e.mods.isPopupMenu()) click (e.position); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { if (wheel) wheel (w.deltaY); } };
    struct Dna { bool have = false; SoundDna d; Snapshot of; };

    int getNumRows() override { return (int) filtered.size(); }
    void paintListBoxItem (int, juce::Graphics&, int, int, bool) override;
    void listBoxItemClicked (int row, const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) clickRow (row, e.x); }
    void timerCallback() override;
    void audioProcessorParameterChanged (juce::AudioProcessor*, int, float) override { dirty.store (true); }
    void audioProcessorChanged (juce::AudioProcessor*, const ChangeDetails&) override {}

    void applyFilters(); void refreshGenerator(); void refreshCompare(); void requestDna(); void listen (int presetRow); void doSave();
    void say (const juce::String& s) { message = s; statusLine.repaint(); }
    void drawCard (juce::Graphics&); void drawDna (juce::Graphics&); void drawHistory (juce::Graphics&);
    void goToMoment (int); juce::String snapProp (int) const; Snapshot snapSound (int) const;
    std::vector<int> engineList() const; juce::String soundName() const;

    Context& ctx; SoundProbe probe; int engine = 0, category = 0, family = 0, charFilter = 0, playing = -2, histFirst = 0, quiet = 0, snapSel = -1;   // playing: -2 nada, -1 sonido actual, 0.. preset
    std::array<bool, numEngines> faceOn {}; std::vector<int> filtered; juce::String message; std::atomic<bool> dirty { false }; std::array<Dna, 2> dna;
    juce::TextEditor search, seed, saveName, saveTags; juce::ListBox list; Painted card, dnaView, history, statusLine;
    Btn favOnly, families, character, hear, saveAs, style, dice, gen, vari, mutate, surprise, useSeed, slotA, slotB, copyAB, saveCat, saveWhat, saveOk, saveNo;
    std::vector<std::unique_ptr<Pill>> loadHow, cats, faces, modes, only, locks, groups; juce::StringArray lockIds; Slide amount; std::array<Snap, 3> snaps; int saveCategory = 0, saveEngine = -1; bool saving = false, adding = false;
};
}
