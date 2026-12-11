#include "LicenseUI.h"
#include "Theme.h"
#include "../Help/I18n.h"

namespace flipper
{
using namespace juce;

static String pk (const char* es, const char* en) { return i18n::pick (es, en); }
static const char* shopURL = "https://viszeversza.shop";
static const char* contactMail = "tmucontacto@gmail.com";

//============================================================================== boton
void PlateButton::paintButton (Graphics& g, bool highlighted, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    if (down) r = r.translated (0.0f, 2.0f);
    const auto c = ! isEnabled() ? fill.withMultipliedSaturation (0.3f).darker (0.4f)
                 : highlighted ? fill.brighter (0.18f) : fill;
    g.setColour (Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (r.translated (0.0f, down ? 1.0f : 4.0f), 10.0f);
    g.setColour (c);
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (theme::black);
    g.drawRoundedRectangle (r, 10.0f, 3.0f);
    g.setColour (Colours::white.withAlpha (0.12f));
    g.drawLine (r.getX() + 12.0f, r.getY() + 5.0f, r.getRight() - 12.0f, r.getY() + 5.0f, 2.0f);
    const auto t = getButtonText();
    const float h = theme::fitHeight (t, r.getWidth() - 28.0f, r.getHeight() * 0.56f);
    theme::drawPrintedText (g, t, r.getCentreX(), r.getCentreY() + 1.0f, h, 0.0f,
                            isEnabled() ? textColour : textColour.withAlpha (0.5f), c, 0.12f, false);
}

//============================================================================== ventana
LicenseOverlay::LicenseOverlay()
    : activateButton ("ACTIVAR", theme::red, theme::cream),
      keepButton ("SEGUIR PROBANDO", theme::mustard, theme::black),
      buyButton ("COMPRAR", theme::ink.brighter (0.25f), theme::mustardHi)
{
    setVisible (false);
    setWantsKeyboardFocus (true);
    setInterceptsMouseClicks (true, true);

    for (auto* ed : { &emailBox, &serialBox })
    {
        ed->setFont (theme::font (30.0f));
        ed->setIndents (16, 14);
        ed->setColour (TextEditor::backgroundColourId, Colour (0xff0d0907));
        ed->setColour (TextEditor::textColourId, theme::cream);
        ed->setColour (TextEditor::highlightColourId, theme::mustard.withAlpha (0.35f));
        ed->setColour (TextEditor::highlightedTextColourId, theme::cream);
        ed->setColour (TextEditor::outlineColourId, theme::gold.withAlpha (0.8f));
        ed->setColour (TextEditor::focusedOutlineColourId, theme::mustardHi);
        ed->setColour (CaretComponent::caretColourId, theme::mustardHi);
        ed->onReturnKey = [this] { tryActivate(); };
        ed->onEscapeKey = [this] { if (state->canPlay()) close(); };
        addAndMakeVisible (*ed);
    }
    serialBox.setMultiLine (true, true);
    serialBox.setReturnKeyStartsNewLine (false);
    serialBox.setFont (theme::font (24.0f));

    activateButton.onClick = [this] { tryActivate(); };
    keepButton.onClick     = [this] { close(); };
    buyButton.onClick      = [] { URL (shopURL).launchInDefaultBrowser(); };
    for (auto* b : { &activateButton, &keepButton, &buyButton }) addAndMakeVisible (*b);
}

LicenseOverlay::~LicenseOverlay() { stopTimer(); }

void LicenseOverlay::open()
{
    state->refresh();
    message = {};
    error = false;
    refreshTexts();
    setVisible (true);
    toFront (false);
    startTimer (1000);
    resized();
    repaint();
    SafePointer<LicenseOverlay> safe (this);
    MessageManager::callAsync ([safe] { if (safe != nullptr && safe->isShowing()) safe->emailBox.grabKeyboardFocus(); });
}

void LicenseOverlay::close()
{
    if (! state->canPlay()) return;          // terminada la prueba no se puede cerrar
    stopTimer();
    setVisible (false);
    if (onClosed) onClosed();
}

void LicenseOverlay::timerCallback()
{
    // si la prueba se termina con la ventana abierta, se saca SEGUIR PROBANDO
    if (wasExpired != ! state->canPlay()) { refreshTexts(); resized(); repaint(); }
}

void LicenseOverlay::refreshTexts()
{
    wasExpired = ! state->canPlay();
    keepButton.setVisible (state->inTrial());
    keepButton.setButtonText (pk ("SEGUIR PROBANDO", "KEEP TRYING"));
    activateButton.setButtonText (pk ("ACTIVAR", "ACTIVATE"));
    buyButton.setButtonText (pk ("COMPRAR", "BUY"));
    emailBox.setTextToShowWhenEmpty (pk ("el mail con el que compraste", "the email you bought it with"), theme::cream.withAlpha (0.35f));
    serialBox.setTextToShowWhenEmpty (pk ("pegá acá el número de serie", "paste your serial number here"), theme::cream.withAlpha (0.35f));
}

void LicenseOverlay::tryActivate()
{
    if (busy) return;
    const auto mail = emailBox.getText(), serial = serialBox.getText();
    if (! license::verify (mail, serial))
    {
        error = true;
        message = pk ("El mail y el serial no coinciden. Revisá que sea el mail de la compra.",
                      "The email and serial don't match. Check it's the email you bought it with.");
        repaint();
        return;
    }

    busy = true;
    error = false;
    message = pk ("Activando… (la primera vez necesita internet)", "Activating… (needs internet the first time)");
    activateButton.setEnabled (false);
    repaint();

    SafePointer<LicenseOverlay> safe (this);
    Thread::launch ([safe, mail, serial]
    {
        const auto r = license::activateOnline (mail, serial);
        MessageManager::callAsync ([safe, mail, serial, r]
        {
            if (auto* self = safe.getComponent())
                self->onlineResult (mail, serial, r);
        });
    });
}

void LicenseOverlay::onlineResult (const String& mail, const String& serial, license::OnlineResult r)
{
    busy = false;
    activateButton.setEnabled (true);
    using R = license::OnlineResult;
    if (r == R::ok && state->activate (mail, serial))
    {
        error = false;
        message = {};
        close();
        return;
    }
    error = true;
    message = r == R::limit    ? pk ("Esta licencia ya se activó en el máximo de compus. Escribime si cambiaste de compu.",
                                     "This license is already active on the maximum number of computers. Write me if you changed computers.")
            : r == R::rejected ? pk ("Esta licencia no es válida. Escribime a ", "This license isn't valid. Write me at ") + contactMail
                               : pk ("No me pude conectar. Revisá tu internet y tocá ACTIVAR de nuevo.",
                                     "Couldn't connect. Check your internet and press ACTIVATE again.");
    repaint();
}

void LicenseOverlay::resized()
{
    auto in = boxArea().reduced (48, 40);
    in.removeFromTop (70 + 6 + 56 + 14 + 120 + 16);
    emailBox.setBounds (in.removeFromTop (64));
    in.removeFromTop (16);
    serialBox.setBounds (in.removeFromTop (104));
    in.removeFromTop (12);
    in.removeFromTop (50);   // mensaje
    in.removeFromTop (12);
    auto row = in.removeFromTop (78);
    activateButton.setBounds (row.removeFromLeft (row.getWidth() / 2 - 8));
    row.removeFromLeft (16);
    buyButton.setBounds (row);
    in.removeFromTop (16);
    keepButton.setBounds (in.removeFromTop (78));
}

void LicenseOverlay::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (0.78f));

    const auto box = boxArea().toFloat();
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (box.translated (0.0f, 10.0f), 22.0f);
    g.setColour (Colour (0xff1a110b));
    g.fillRoundedRectangle (box, 22.0f);
    g.setColour (theme::red);
    g.drawRoundedRectangle (box.reduced (4.0f), 20.0f, 8.0f);
    g.setColour (theme::gold.withAlpha (0.7f));
    g.drawRoundedRectangle (box.reduced (14.0f), 14.0f, 2.0f);

    auto in = boxArea().reduced (48, 40).toFloat();
    const bool expired = ! state->canPlay();
    const bool active = state->isActive();

    // titulo
    const String title = active  ? pk ("FLIPPER ACTIVADO", "FLIPPER ACTIVATED")
                       : expired ? pk ("SE TERMINÓ LA PRUEBA", "YOUR TRIAL IS OVER")
                                 : pk ("FLIPPER · MODO PRUEBA", "FLIPPER · TRIAL MODE");
    auto r = in.removeFromTop (70.0f);
    theme::drawPrintedText (g, title, r.getCentreX(), r.getCentreY(), theme::fitHeight (title, r.getWidth(), 66.0f),
                            0.0f, theme::mustard, theme::black, 0.3f);
    in.removeFromTop (6.0f);

    // dias (terminada la prueba, esa linea es para la explicacion)
    if (! expired)
    {
        r = in.removeFromTop (56.0f);
        const int d = state->daysLeft();
        const String days = active ? state->getEmail().toUpperCase()
                          : d == 1 ? pk ("QUEDA 1 DÍA", "1 DAY LEFT")
                                   : pk ("QUEDAN ", "") + String (d) + pk (" DÍAS", " DAYS LEFT");
        theme::drawPrintedText (g, days, r.getCentreX(), r.getCentreY(), theme::fitHeight (days, r.getWidth(), 50.0f),
                                0.0f, theme::cream, theme::black, 0.2f);
        in.removeFromTop (14.0f);
    }

    // explicacion
    r = in.removeFromTop (expired ? 190.0f : 120.0f);
    const String body = expired
        ? pk ("Pasaron los 7 días. Para seguir usando FLIPPER, activalo con el mail de la compra y tu número de serie. "
              "Tus proyectos y presets quedan como estaban.",
              "Your 7 days are up. To keep using FLIPPER, activate it with the email you bought it with and your serial number. "
              "Your projects and presets stay as they were.")
        : pk ("FLIPPER funciona completo durante 7 días. Si ya lo compraste, activalo con tu mail y tu número de serie "
              "(una sola vez por compu).",
              "FLIPPER works fully for 7 days. If you already bought it, activate it with your email and serial number "
              "(once per computer).");
    AttributedString as;
    as.append (body, theme::font (27.0f), theme::cream.withAlpha (0.88f));
    as.setJustification (Justification::centred);
    as.setLineSpacing (4.0f);
    as.setWordWrap (AttributedString::byWord);
    TextLayout tl;
    tl.createLayout (as, r.getWidth());
    tl.draw (g, r.withSizeKeepingCentre (r.getWidth(), jmin (r.getHeight(), tl.getHeight())));

    // marcos de los campos
    for (auto* ed : { &emailBox, &serialBox })
    {
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (ed->getBounds().toFloat().expanded (5.0f), 10.0f);
        g.setColour (ed->hasKeyboardFocus (true) ? theme::mustardHi : theme::gold.withAlpha (0.6f));
        g.drawRoundedRectangle (ed->getBounds().toFloat().expanded (5.0f), 10.0f, 2.5f);
    }

    // mensaje
    auto msg = Rectangle<float> (in.getX(), (float) serialBox.getBottom() + 12.0f, in.getWidth(), 50.0f);
    const String m = message.isNotEmpty() ? message
                   : String (shopURL).fromFirstOccurrenceOf ("//", false, false) + String::fromUTF8 ("  ·  ") + contactMail;
    g.setFont (theme::font (24.0f));
    g.setColour (error ? Colour (0xffff6b5a) : theme::cream.withAlpha (0.55f));
    g.drawFittedText (m, msg.toNearestInt(), Justification::centred, 2);
}

//============================================================================== cartelito
DemoBadge::DemoBadge()
{
    setMouseCursor (MouseCursor::PointingHandCursor);
    getProperties().set ("help", "ui:demo");
}

void DemoBadge::update()
{
    const bool act = state->isActive();
    const int d = state->canPlay() ? state->daysLeft() : 0;
    if (act != shownActive || d != shownDays)
    {
        shownActive = act;
        shownDays = d;
        setVisible (! act);
        repaint();
    }
}

void DemoBadge::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    const bool over = shownDays <= 0;
    g.setColour (Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), r.getHeight() * 0.5f);
    g.setColour (over ? theme::red : Colour (0xff1a110b));
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (over ? theme::cream : theme::mustard);
    g.drawRoundedRectangle (r.reduced (1.5f), r.getHeight() * 0.5f, 3.0f);
    const String t = over ? pk ("DEMO TERMINADA · ACTIVAR", "TRIAL OVER · ACTIVATE")
                          : String::fromUTF8 ("DEMO  ·  ") + (shownDays == 1 ? pk ("1 DÍA", "1 DAY")
                                                          : String (shownDays) + pk (" DÍAS", " DAYS"));
    theme::drawPrintedText (g, t, r.getCentreX(), r.getCentreY() + 1.0f, theme::fitHeight (t, r.getWidth() - 36.0f, r.getHeight() * 0.6f),
                            0.0f, over ? theme::cream : theme::mustardHi, theme::black, 0.15f, false);
}
}
