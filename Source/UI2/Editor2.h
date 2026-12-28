#pragma once
#include "Design2.h"
#include "Play2.h"
#include "Lab2.h"
#include "Extras2.h"
#include "../Help/HelpUI.h"
#include "../UI/Controls.h"

/** Editor V2: 1280 x 800 (16:10), escalas 100 / 125 / 150 y arrastre libre con la misma proporcion. */
class FlipperEditorV2 : public juce::AudioProcessorEditor, private juce::ChangeListener,
                        private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater, private juce::Timer
{
public:
    static constexpr int W = 1280, H = 800;
    explicit FlipperEditorV2 (FlipperProcessor&);
    ~FlipperEditorV2() override;
    void resized() override;
    void setMode (flipper::UiMode);
    void selectEngine (int);
    int getControlParameterIndex (juce::Component&) override;     // FL: Link to controller
    void setScalePercent (int);

    flipper::v2::Context ctx; std::unique_ptr<flipper::SoundProbe> ear;
    std::unique_ptr<flipper::v2::DesignScreen> design;
    std::unique_ptr<flipper::v2::PlayScreen> play;
    std::unique_ptr<flipper::v2::LabScreen> lab;
    flipper::v2::LessonRun lesson { ctx };
    std::unique_ptr<flipper::v2::Coach> coach;
    std::unique_ptr<flipper::v2::Tour2> tour;
    std::unique_ptr<flipper::v2::License2> license;
    flipper::v2::DemoTag demo;
    void startTour();
    void refreshDemo();
    juce::Rectangle<int> locateTour (const juce::String& target);
    void goToStep();                                              // MAESTRO: muestra la perilla del paso actual
    juce::Component root;

private:
    void build();
    void drawFixed (juce::Graphics&);
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override;
    void timerCallback() override { refreshDemo(); }              // una vez por segundo, solo sin activar
    juce::String paramOf (juce::Component*) const;
    void paramMenu (const juce::String&, juce::Point<int> screen);
    void scaleMenu();
    juce::Rectangle<int> locateStep();
    void stepPreset (int);
    void refreshHeader();
    struct Lcd : juce::Component
    {
        juce::String name, meta; bool fav = false; float reserved() const { return getWidth() > 400 ? 220.0f : 96.0f; } std::function<void (int)> onAction;   // -1, +1, 0 = favorito, 2 = LAB
        void paint (juce::Graphics&) override; void mouseUp (const juce::MouseEvent&) override;
    };
    struct RightClick : juce::MouseListener { explicit RightClick (FlipperEditorV2& e) : ed (e) {} void mouseDown (const juce::MouseEvent&) override; FlipperEditorV2& ed; } rightClick { *this };

    FlipperProcessor& proc;
    flipper::FlipperLookAndFeel lnf;
    flipper::v2::StaticLayer fixed;
    std::vector<std::unique_ptr<flipper::v2::Btn>> btns;
    flipper::v2::Btn *mode[3] {}, *slotA = nullptr, *slotB = nullptr, *langEs = nullptr, *langEn = nullptr;
    Lcd lcd;
    std::unique_ptr<flipper::HelpTooltipWindow> tips;
    std::map<juce::String, int> paramIndex;
    bool tourAfterLicense = false;
    flipper::UiMode current = flipper::UiMode::design;
};
