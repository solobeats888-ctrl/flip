#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_cryptography/juce_cryptography.h>
#include <atomic>

/**
    Licencia de FLIPPER + prueba de 7 dias.

    - Serial: firma RSA de "mail|FLIPPER1" (misma clave privada que el resto de los plugins de
      Viszeversza; FLIPPER solo tiene la publica, asi que puede comprobar un serial pero no fabricarlo).
      Activacion online una sola vez por compu (viszeversza.shop/api/activar, producto "flipper").
    - Prueba: sin serial, FLIPPER funciona completo durante 7 dias desde la primera vez que se abre.
      La fecha se guarda firmada en dos lugares distintos de la compu (si se borra uno, vale el otro;
      si se toca a mano, la prueba se termina) y, cuando hay internet, tambien en la pagina
      (viszeversza.shop/api/prueba), asi reinstalar no la reinicia.
    - Terminada la prueba, FLIPPER no suena hasta que se active.
*/
namespace flipper::license
{
constexpr int trialDays = 7;

bool verify (const juce::String& email, const juce::String& serial);
juce::String normaliseEmail (const juce::String&);
juce::String cleanSerial (const juce::String&);
juce::String deviceID();

enum class OnlineResult { ok, limit, rejected, network };
/** Bloquea mientras espera la respuesta: llamarla desde un hilo aparte. */
OnlineResult activateOnline (const juce::String& email, const juce::String& serial);

/** Estado compartido por todas las instancias de FLIPPER abiertas. */
class State : private juce::Timer
{
public:
    State();
    ~State() override;

    /** Con serial activado. */
    bool isActive() const noexcept { return active.load(); }
    /** Sin serial pero con dias de prueba. */
    bool inTrial() const noexcept  { return ! active.load() && ! expired.load(); }
    /** Lo lee el hilo de audio: si es false, FLIPPER no suena. */
    bool canPlay() const noexcept  { return active.load() || ! expired.load(); }
    /** Dias de prueba que quedan (0 = terminada). */
    int daysLeft() const noexcept  { return days.load(); }
    juce::String getEmail() const;

    /** Guarda la licencia (despues de que el servidor la acepto). */
    bool activate (const juce::String& email, const juce::String& serial);
    /** Vuelve a leer la fecha y recalcula los dias (lo hace solo cada minuto). */
    void refresh();
    /** La pagina dice desde cuando prueba esta compu (ms); si es antes, vale esa fecha. */
    void mergeServerStart (juce::int64 startMs);
    juce::int64 trialStart() const noexcept { return start.load(); }

    //==== para las pruebas automaticas
    static juce::File storageRoot();                       // carpeta de los archivos de la prueba
    static void setNowForTests (juce::int64 ms);           // 0 = reloj real

private:
    void timerCallback() override { refresh(); }
    void loadLicense();
    void askServer();

    std::atomic<bool> active { false }, expired { false };
    std::atomic<int> days { trialDays };
    std::atomic<juce::int64> start { 0 }, serverStart { 0 };
    juce::String email;
    juce::CriticalSection lock;
    bool asked = false;
};
}
