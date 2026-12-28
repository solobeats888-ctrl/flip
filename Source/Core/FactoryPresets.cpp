#include "FactoryPresets.h"
#include <map>

namespace flipper
{
using namespace juce;

namespace
{
/**
    Presets de fabrica: sonidos ORIGINALES que recrean la funcion de los clasicos de cada
    maquina (bajo grueso, brass, piano de tines, organo, pad con chorus...), con valores y
    nombres propios. No contienen datos de los bancos de fabrica de ningun sintetizador.

    engines: indices de los motores encendidos. values: "clave=valor" en unidades reales;
    la clave sin '@' lleva el prefijo del primer motor; con '@' es un id completo.
*/
/** familia y uso son letras (ver PresetManager); roles: funcion de cada motor (solo hibridos); traits: rasgos medidos en el audio. */
struct Def { const char* name; const char* engines; char family, use; const char* roles; const char* traits; const char* description; const char* values; };

const Def defs[] = {
#include "FactoryTable.inc"
};
}

std::vector<PresetManager::Preset> buildFactoryPresets (const AudioProcessorValueTreeState& state)
{
    std::vector<PresetManager::Preset> out;
    for (const auto& d : defs)
    {
        PresetManager::Preset p;
        p.factory = true;
        p.name = d.name;

        std::map<String, float> v;   // id -> valor normalizado
        for (auto* prm : state.processor.getParameters())
            if (auto* rp = dynamic_cast<RangedAudioParameter*> (prm))
                v[rp->getParameterID()] = rp->getDefaultValue();

        const auto list = StringArray::fromTokens (d.engines, ",", "");
        for (int e = 0; e < numEngines; ++e)
        {
            const bool on = list.contains (String (e));
            v[ids::engineOn (e)] = on ? 1.0f : 0.0f;
            v[ids::engineLevel (e)] = 0.8f;
        }
        // crudos: los procesamientos generales prendidos pero en cero, para que el sonido salga solo del motor
        for (auto id : { "character", "macro_space", "macro_texture", "macro_movement" }) v[id] = 0.0f;
        v["m1_fx_type"] = 0.0f; v["vcs3_reverb"] = 0.0f; v["juno_chorus"] = 0.0f;
        v.erase (ids::fxBypass);

        const String prefix = String (engines()[(size_t) list[0].getIntValue()].id) + "_";
        for (auto& token : StringArray::fromTokens (d.values, " ", ""))
        {
            if (! token.contains ("=")) continue;
            String key = token.upToFirstOccurrenceOf ("=", false, false);
            if (token.startsWithChar ('~'))   // ~fuente>parametro=cantidad: una ruta de modulacion
            {
                p.values.push_back ({ "@mod|" + token.substring (1).upToFirstOccurrenceOf (">", false, false) + "|" + token.fromFirstOccurrenceOf (">", false, false).upToFirstOccurrenceOf ("=", false, false),
                                      token.fromFirstOccurrenceOf ("=", false, false).getFloatValue() });
                continue;
            }
            const float real = token.fromFirstOccurrenceOf ("=", false, false).getFloatValue();
            key = key.startsWith ("@") ? key.substring (1) : prefix + key;
            auto* prm = state.getParameter (key);
            jassert (prm != nullptr);   // un nombre mal escrito en la tabla
            if (prm != nullptr) v[key] = prm->convertTo0to1 (real);
        }

        for (auto& [id, val] : v) p.values.push_back ({ id, val });
        p.values.push_back ({ "@v2", 1.0f });
        p.values.push_back ({ "@mods", 1.0f });   // trae sus rutas (o ninguna): al cargarlo se limpian las anteriores
        p.category = PresetManager::categoryFor (p.values);
        for (int e = 0; e < numEngines; ++e) p.engineOn[(size_t) e] = v[ids::engineOn (e)] > 0.5f;
        p.character = v[ids::character];
        p.tags.add (String::fromUTF8 ("FÁBRICA"));
        p.family = d.family; p.use = d.use; p.roles = d.roles; p.traits = d.traits; p.description = String::fromUTF8 (d.description);
        out.push_back (std::move (p));
    }
    return out;
}

const std::vector<PresetManager::Preset>& factoryPresets (const AudioProcessorValueTreeState& state)
{
    static const auto list = buildFactoryPresets (state);   // una sola vez: son iguales en todas las copias
    return list;
}
}
