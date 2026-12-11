#include "License.h"
#include <juce_core/juce_core.h>

using namespace juce;

namespace flipper::license
{
namespace
{
// Clave publica de Viszeversza (la privada vive solo en la pagina y en el generador de seriales)
const char* publicKey() { return "10001,b2f722fe69ff7f08fc8393ab18501eec312853eba13e56d075acfba4e84f4de88829aabf882a60fa09e447fbb89e2e068c9916383da7a4121c7341d0840c4952a5942afd6300b5b0b7de0333a627497d"; }
// Tiene que ser la misma etiqueta que SERIAL_TAG.flipper en la pagina (api.js) y en venta-manual.py
const char* serialTag() { return "FLIPPER1"; }

#ifndef FLIPPER_SHOP_URL
 #define FLIPPER_SHOP_URL "https://viszeversza.shop"
#endif

// firma de los archivos de la prueba (para que no se puedan cambiar a mano)
const char* trialSalt() { return "flp|vszv|7d|pinball-grotesco|0x5eed"; }
constexpr int64 dayMs = 24LL * 60 * 60 * 1000;

std::atomic<int64> fakeNow { 0 };
int64 now() { const auto f = fakeNow.load(); return f != 0 ? f : Time::currentTimeMillis(); }

File licenseFile()
{
   #if FLIPPER_SNAPSHOT
    return State::storageRoot().getChildFile ("FLIPPER-licencia.xml");
   #elif JUCE_MAC
    return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Application Support/FLIPPER/FLIPPER-licencia.xml");
   #else
    return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("FLIPPER/FLIPPER-licencia.xml");
   #endif
}

/** Los dos lugares donde se guarda la fecha de la prueba. */
std::array<File, 2> trialFiles()
{
   #if FLIPPER_SNAPSHOT
    const auto root = State::storageRoot();
    return { root.getChildFile ("FLIPPER-prueba.xml"), root.getChildFile ("b/.flp.dat") };
   #elif JUCE_MAC
    const auto lib = File::getSpecialLocation (File::userApplicationDataDirectory);   // ~/Library
    return { lib.getChildFile ("Application Support/FLIPPER/FLIPPER-prueba.xml"),
             lib.getChildFile ("Preferences/.com.viszeversza.flp.dat") };
   #elif JUCE_WINDOWS
    return { File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("FLIPPER/FLIPPER-prueba.xml"),
             File::getSpecialLocation (File::windowsLocalAppData).getChildFile ("Viszeversza/.flp.dat") };
   #else
    const auto d = File::getSpecialLocation (File::userApplicationDataDirectory);
    return { d.getChildFile ("FLIPPER/FLIPPER-prueba.xml"), d.getChildFile (".viszeversza/.flp.dat") };
   #endif
}

String signTrial (int64 s, int64 l, const String& dev)
{
    const String msg = String (trialSalt()) + "|" + String (s) + "|" + String (l) + "|" + dev;
    return SHA256 (msg.toRawUTF8(), msg.getNumBytesAsUTF8()).toHexString().substring (0, 32);
}

struct Record { int64 s = 0, l = 0; };
enum class Read { missing, ok, otherDevice, tampered };

Read readTrial (const File& f, Record& r)
{
    if (! f.existsAsFile()) return Read::missing;
    auto xml = XmlDocument::parse (f);
    if (xml == nullptr) return Read::tampered;
    const auto dev = xml->getStringAttribute ("d");
    r.s = xml->getStringAttribute ("s").getLargeIntValue();
    r.l = xml->getStringAttribute ("l").getLargeIntValue();
    if (dev != deviceID()) return Read::otherDevice;   // copiado de otra compu: no cuenta
    if (r.s <= 0 || r.l < r.s || xml->getStringAttribute ("h") != signTrial (r.s, r.l, dev)) return Read::tampered;
    return Read::ok;
}

void writeTrial (const File& f, const Record& r, bool tampered)
{
    XmlElement xml ("FLP");
    const auto dev = deviceID();
    xml.setAttribute ("s", String (r.s));
    xml.setAttribute ("l", String (r.l));
    xml.setAttribute ("d", dev);
    // una prueba tocada a mano queda marcada como terminada para siempre
    xml.setAttribute ("h", tampered ? String ("x") : signTrial (r.s, r.l, dev));
    f.getParentDirectory().createDirectory();
    xml.writeTo (f);
}
}

//==============================================================================
String normaliseEmail (const String& e) { return e.trim().toLowerCase(); }
String cleanSerial (const String& s)    { return s.toLowerCase().retainCharacters ("0123456789abcdef"); }

bool verify (const String& email, const String& serial)
{
    const auto mail = normaliseEmail (email);
    const auto hex = cleanSerial (serial);
    if (mail.isEmpty() || ! mail.containsChar ('@') || hex.length() < 32) return false;

    BigInteger sig;
    sig.parseString (hex, 16);
    RSAKey key (publicKey());
    if (! key.isValid() || ! key.applyToValue (sig)) return false;

    const auto msg = mail + "|" + serialTag();
    const auto digest = SHA256 (msg.toRawUTF8(), msg.getNumBytesAsUTF8()).toHexString();
    BigInteger expected;
    expected.parseString (digest, 16);
    return sig == expected;
}

String deviceID()
{
    auto id = SystemStats::getUniqueDeviceID();
    if (id.isEmpty()) id = SystemStats::getComputerName() + SystemStats::getFullUserName();
    return SHA256 (id.toRawUTF8(), id.getNumBytesAsUTF8()).toHexString().substring (0, 40);
}

static var postJSON (const String& path, const var& body, int& status)
{
    auto url = URL (String (FLIPPER_SHOP_URL) + path).withPOSTData (JSON::toString (body, true));
    auto opts = URL::InputStreamOptions (URL::ParameterHandling::inPostData)
                    .withExtraHeaders ("Content-Type: application/json")
                    .withConnectionTimeoutMs (12000)
                    .withStatusCode (&status);
    auto stream = url.createInputStream (opts);
    if (stream == nullptr) return {};
    return JSON::parse (stream->readEntireStreamAsString());
}

OnlineResult activateOnline (const String& email, const String& serial)
{
    DynamicObject::Ptr o = new DynamicObject();
    o->setProperty ("email", normaliseEmail (email));
    o->setProperty ("serial", cleanSerial (serial));
    o->setProperty ("device", deviceID());
    o->setProperty ("product", "flipper");

    int status = 0;
    const auto reply = postJSON ("/api/activar", var (o.get()), status);
    if (reply.isVoid()) return OnlineResult::network;
    if ((bool) reply.getProperty ("ok", false)) return OnlineResult::ok;
    if (reply.getProperty ("error", {}).toString() == "limite") return OnlineResult::limit;
    if (status == 403 || reply.getProperty ("error", {}).toString() == "serial") return OnlineResult::rejected;
    return OnlineResult::network;
}

//============================================================================== State
File State::storageRoot()
{
    if (auto* env = std::getenv ("FLIPPER_LICENSE_DIR")) return File (String (env));
    return File::getSpecialLocation (File::tempDirectory).getChildFile ("flipper-license-test");
}

void State::setNowForTests (int64 ms) { fakeNow.store (ms); }

State::State()
{
   #if FLIPPER_SIN_SERIAL
    // version personal de Viszeversza: sin serial ni prueba
    email = "viszeversza";
    active = true;
    return;
   #endif
    loadLicense();
    refresh();
   #if ! FLIPPER_SNAPSHOT
    if (! active.load())
    {
        // la prueba se recalcula cada minuto (se termina aunque la sesion siga abierta)
        if (MessageManager::getInstanceWithoutCreating() != nullptr && MessageManager::getInstance()->isThisTheMessageThread())
            startTimer (60 * 1000);
        askServer();
    }
   #endif
}

State::~State() { stopTimer(); }

String State::getEmail() const { const ScopedLock sl (lock); return email; }

void State::loadLicense()
{
    if (auto xml = XmlDocument::parse (licenseFile()))
    {
        const auto m = xml->getStringAttribute ("email"), s = xml->getStringAttribute ("serial");
        if (verify (m, s)) { const ScopedLock sl (lock); email = normaliseEmail (m); active = true; }
    }
}

bool State::activate (const String& m, const String& s)
{
    if (! verify (m, s)) return false;
    XmlElement xml ("FLIPPERLicense");
    xml.setAttribute ("email", normaliseEmail (m));
    xml.setAttribute ("serial", cleanSerial (s));
    auto f = licenseFile();
    f.getParentDirectory().createDirectory();
    xml.writeTo (f);
    { const ScopedLock sl (lock); email = normaliseEmail (m); }
    active = true;
    stopTimer();
    return true;
}

void State::refresh()
{
    if (active.load()) return;

    const auto t = now();
    const auto files = trialFiles();
    Record rec;
    bool found = false, tampered = false;
    for (auto& f : files)
    {
        Record r;
        const auto res = readTrial (f, r);
        if (res == Read::tampered) tampered = true;
        if (res != Read::ok) continue;
        rec.s = found ? jmin (rec.s, r.s) : r.s;
        rec.l = found ? jmax (rec.l, r.l) : r.l;
        found = true;
    }
    if (! found) rec = { t, t };                     // primera vez: arranca la prueba

    const auto server = serverStart.load();
    if (server > 0 && server < rec.s) rec.s = server;
    if (t < rec.l - dayMs / 4) tampered = true;      // el reloj se atraso a mano
    rec.l = jmax (rec.l, t);

    for (auto& f : files) writeTrial (f, rec, tampered);

    const auto end = rec.s + (int64) trialDays * dayMs;
    const bool over = tampered || t >= end;
    const int left = over ? 0 : jlimit (1, trialDays, (int) ((end - t + dayMs - 1) / dayMs));

    start = rec.s;
    expired = over;
    days = left;
}

void State::mergeServerStart (int64 s)
{
    if (s <= 0 || s > now()) return;
    if (s < start.load()) { serverStart = s; refresh(); }
}

void State::askServer()
{
    if (asked) return;
    asked = true;
    const auto mine = start.load();
    Thread::launch ([mine]
    {
        DynamicObject::Ptr o = new DynamicObject();
        o->setProperty ("device", deviceID());
        o->setProperty ("product", "flipper");
        o->setProperty ("start", mine);
        int status = 0;
        const auto reply = postJSON ("/api/prueba", var (o.get()), status);
        if (! (bool) reply.getProperty ("ok", false)) return;   // sin internet: vale lo guardado en la compu
        const auto s = (int64) reply.getProperty ("start", var ((int64) 0));
        // vuelve al hilo de mensajes; si ya se cerraron todos los FLIPPER, se descarta
        MessageManager::callAsync ([s]
        {
            if (auto st = SharedResourcePointer<State>::getSharedObjectWithoutCreating())
                (*st)->mergeServerStart (s);
        });
    });
}
}
