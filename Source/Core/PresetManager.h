#pragma once
#include "SoundGenerator.h"

namespace flipper
{
/**
    Presets del usuario en ~/Library/Application Support/Viszeversza/FLIPPER/Presets (Mac)
    o %APPDATA%\Viszeversza\FLIPPER\Presets (Windows). Un archivo .flipper por preset (XML).
    Solo se toca desde el hilo de mensajes (nunca desde el audio).
*/
class PresetManager
{
public:
    struct Preset
    {
        juce::File file;
        juce::String name, category;
        juce::StringArray tags;
        bool favorite = false;
        bool factory = false;
        Snapshot values;
        std::array<bool, numEngines> engineOn {};
        float character = 0.5f;
        // ficha (V2). En un preset propio puede venir vacia.
        char family = 0, use = 0;                    // ver familyName / useText
        juce::String roles, traits, description;     // roles: una letra por motor encendido, en orden
    };

    static constexpr const char* families = "BLPDKRSTFX";
    /** El motor de un preset individual; -1 si suma varios (o ninguno). */
    static int singleEngine (const Preset& p) { int e = -1, n = 0; for (int k = 0; k < numEngines; ++k) if (p.engineOn[(size_t) k]) { e = k; ++n; } return n == 1 ? e : -1; }

    static juce::String familyName (char);           // B = BAJOS ... (ya traducido)
    static juce::String useText (char);
    static juce::String traitText (char);
    static juce::String synthesisType (int engine);
    juce::File save (const juce::String& name, const juce::String& category, const juce::String& tags, bool favorite, const Snapshot&, const juce::String& roles, const juce::String& description);

    static const juce::StringArray& categories();   // ANALÓGICO, FM, PCM, MODULAR, HÍBRIDO
    static juce::String categoryFor (const Snapshot&);

    explicit PresetManager (juce::File folder = defaultFolder());
    static juce::File defaultFolder();

    void rescan();
    void setFactory (const std::vector<Preset>& list) { factory = &list; }
    void setFactory (std::vector<Preset>&&) = delete;
    const std::vector<Preset>& all() const noexcept { return presets; }

    juce::File save (const juce::String& name, const juce::String& category,
                     const juce::String& tags, bool favorite, const Snapshot&);
    bool setFavorite (const juce::File&, bool);
    bool setFavorite (const Preset&, bool);

private:
    static bool read (const juce::File&, Preset&);
    juce::File folder;
    std::vector<Preset> presets;
    const std::vector<Preset>* factory = nullptr;   // la misma lista para todas las copias del plugin
    juce::StringArray factoryFavourites() const;
};
}
