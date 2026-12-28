#include "../Help/I18n.h"
#include "PresetManager.h"

namespace flipper
{
using namespace juce;

const StringArray& PresetManager::categories()
{
    static const StringArray c { String::fromUTF8 ("ANALÓGICO"), "FM", "PCM", "MODULAR", String::fromUTF8 ("HÍBRIDO") };
    return c;
}

String PresetManager::categoryFor (const Snapshot& s)
{
    std::vector<int> active;
    for (int e = 0; e < numEngines; ++e)
        for (auto& [id, v] : s)
            if (id == ids::engineOn (e) && v > 0.5f) active.push_back (e);

    if (active.size() != 1) return categories()[4];
    switch (active.front())
    {
        case 5:  return categories()[1];              // DX7
        case 6:  return categories()[2];              // M1
        case 7: case 8: return categories()[3];       // ARP 2600, VCS3
        default: return categories()[0];              // analogicos
    }
}

File PresetManager::defaultFolder()
{
    return File::getSpecialLocation (File::userApplicationDataDirectory)
               .getChildFile ("Viszeversza").getChildFile ("FLIPPER").getChildFile ("Presets");
}

static String es_en (const char* a, const char* b) { return i18n::pick (a, b); }

String PresetManager::familyName (char f)
{
    switch (f)
    {
        case 'B': return es_en ("BAJOS", "BASSES");    case 'L': return "LEADS";                       case 'P': return "PLUCKS";
        case 'D': return "PADS";                       case 'K': return es_en ("TECLAS", "KEYS");      case 'R': return "BRASS";
        case 'S': return es_en ("CUERDAS", "STRINGS"); case 'T': return es_en ("TEXTURAS", "TEXTURES"); case 'F': return "FX";
        case 'X': return "EXPERIMENTAL";               default: return {};
    }
}
String PresetManager::useText (char u)
{
    switch (u)
    {
        case 'b': return es_en ("Bajo principal del beat", "Main bass line");
        case '8': return es_en ("808 o sub junto al bombo", "808 or sub with the kick");
        case 'w': return es_en ("Bajo con movimiento", "Moving bass");
        case 'm': return es_en ("Melodía principal", "Main melody");
        case 'c': return es_en ("Contramelodía o respuesta", "Counter-melody or answer");
        case 'h': return es_en ("Acordes de la base", "Backing chords");
        case 'i': return es_en ("Intro, puente o corte", "Intro, bridge or break");
        case 'f': return es_en ("Fondo detrás de la voz", "Bed behind the vocal");
        case 'r': return es_en ("Riff corto y repetido", "Short repeated riff");
        case 'a': return es_en ("Arpegio o secuencia", "Arpeggio or sequence");
        case 'g': return es_en ("Transición o golpe de efecto", "Transition or impact");
        case 'p': return es_en ("Percusión", "Percussion");
        case 'e': return es_en ("Efecto puntual", "One-off effect");
        case 's': return es_en ("Stab marcando el compás", "Stab on the beat");
        default: return {};
    }
}
String PresetManager::traitText (char t)
{
    switch (t)
    {
        case 'b': return es_en ("brillante", "bright");    case 'o': return es_en ("oscuro", "dark");          case 'g': return es_en ("con peso grave", "low weight");
        case 'c': return es_en ("corto", "short");         case 's': return es_en ("sostenido", "sustained");  case 'l': return es_en ("ataque lento", "slow attack");
        case 'm': return es_en ("se mueve", "moving");     case 'r': return es_en ("con ruido", "noisy");      case 'q': return es_en ("cola larga", "long tail");
        default: return {};
    }
}
String PresetManager::synthesisType (int e)
{
    switch (e)
    {
        case 0: return es_en ("sustractiva de 3 osciladores", "3-oscillator subtractive"); case 1: return es_en ("sustractiva con Poly-Mod", "subtractive with Poly-Mod");
        case 2: return es_en ("sustractiva de 2 VCO", "2-VCO subtractive");                case 3: return es_en ("sustractiva DCO con sub", "DCO subtractive with sub");
        case 4: return es_en ("sustractiva de 2 capas", "2-layer subtractive");            case 5: return es_en ("FM de 6 operadores", "6-operator FM");
        case 6: return es_en ("muestras + filtro", "samples + filter");                    case 7: return es_en ("modular con cables", "patch-cable modular");
        case 8: return es_en ("modular con matriz de pines", "pin-matrix modular");        default: return {};
    }
}

PresetManager::PresetManager (File f) : folder (std::move (f)) {}

bool PresetManager::read (const File& file, Preset& p)
{
    auto xml = parseXML (file);
    if (xml == nullptr || ! xml->hasTagName ("FLIPPER_PRESET")) return false;

    p.file = file;
    p.name = xml->getStringAttribute ("name", file.getFileNameWithoutExtension());
    p.category = xml->getStringAttribute ("category", categories()[4]);
    p.tags = StringArray::fromTokens (xml->getStringAttribute ("tags"), ",", "");
    p.tags.trim(); p.tags.removeEmptyStrings();
    p.favorite = xml->getBoolAttribute ("favorite");
    p.roles = xml->getStringAttribute ("roles"); p.description = xml->getStringAttribute ("description");
    p.values.clear();
    for (auto* e : xml->getChildWithTagNameIterator ("PARAM"))
        p.values.push_back ({ e->getStringAttribute ("id"), (float) e->getDoubleAttribute ("value") });

    // presets guardados antes de la V2: los interruptores van prendidos y el M1 usa sus muestras de siempre
    auto missing = [&p] (const String& id, float v) { for (auto& kv : p.values) if (kv.first == id) return; p.values.push_back ({ id, v }); };
    for (int i = 0; i < numFx; ++i) missing (ids::fx (i), 1.0f);
    missing ("@v2", 1.0f);
    missing ("m1_s1_extra", 0.0f); missing ("m1_s2_extra", 0.0f);

    for (int e = 0; e < numEngines; ++e)
        for (auto& [id, v] : p.values)
            if (id == ids::engineOn (e)) p.engineOn[(size_t) e] = v > 0.5f;
    for (auto& [id, v] : p.values)
        if (id == ids::character) p.character = v;
    return true;
}

StringArray PresetManager::factoryFavourites() const
{
    StringArray s;
    s.addLines (folder.getChildFile ("favoritos_de_fabrica.txt").loadFileAsString());
    s.removeEmptyStrings();
    return s;
}

bool PresetManager::setFavorite (const Preset& p, bool fav)
{
    if (! p.factory) return setFavorite (p.file, fav);
    if (! folder.createDirectory()) return false;
    auto s = factoryFavourites();
    s.removeString (p.name);
    if (fav) s.add (p.name);
    return folder.getChildFile ("favoritos_de_fabrica.txt").replaceWithText (s.joinIntoString ("\n"));
}

void PresetManager::rescan()
{
    presets.clear();
    const auto favs = factoryFavourites();
    if (factory != nullptr) for (auto p : *factory) { p.favorite = favs.contains (p.name); presets.push_back (std::move (p)); }
    const size_t firstUser = presets.size();
    for (const auto& entry : RangedDirectoryIterator (folder, false, "*.flipper"))
    {
        Preset p;
        if (read (entry.getFile(), p)) presets.push_back (std::move (p));
    }
    std::sort (presets.begin() + (long) firstUser, presets.end(),
               [] (const Preset& a, const Preset& b) { return a.name.compareNatural (b.name) < 0; });
}

File PresetManager::save (const String& name, const String& category, const String& tags, bool favorite, const Snapshot& values)
{
    return save (name, category, tags, favorite, values, {}, {});
}

File PresetManager::save (const String& name, const String& category, const String& tags,
                          bool favorite, const Snapshot& values, const String& roles, const String& description)
{
    if (! folder.createDirectory()) return {};

    XmlElement xml ("FLIPPER_PRESET");
    xml.setAttribute ("version", 1);
    xml.setAttribute ("name", name);
    xml.setAttribute ("category", category);
    xml.setAttribute ("tags", tags);
    xml.setAttribute ("favorite", favorite);
    if (roles.isNotEmpty()) xml.setAttribute ("roles", roles);
    if (description.isNotEmpty()) xml.setAttribute ("description", description);
    for (auto& [id, v] : values)
    {
        auto* e = xml.createNewChildElement ("PARAM");
        e->setAttribute ("id", id);
        e->setAttribute ("value", (double) v);
    }

    auto safe = File::createLegalFileName (name).trim();
    if (safe.isEmpty()) safe = "Preset";
    auto file = folder.getChildFile (safe + ".flipper");
    if (file.existsAsFile()) file = file.getNonexistentSibling (false);
    return xml.writeTo (file) ? file : File();
}

bool PresetManager::setFavorite (const File& file, bool fav)
{
    auto xml = parseXML (file);
    if (xml == nullptr) return false;
    xml->setAttribute ("favorite", fav);
    return xml->writeTo (file);
}
}
