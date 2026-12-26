#pragma once
#include "SoundGenerator.h"

namespace flipper
{
/** Historial visual de LAB: los sonidos por los que pasaste, con lo que hiciste en cada uno (hilo de mensajes). */
class Timeline
{
public:
    struct Moment { juce::juce_wchar kind = 'E'; juce::String title, sub, name; Snapshot sound; };

    const std::vector<Moment>& all() const noexcept { return moments; }
    int current() const noexcept { return cur; }

    /** Donde esta parado el sonido actual. Si no coincide con ningun momento, devuelve false. */
    bool locate (const Snapshot& now)
    {
        if (cur >= 0 && SoundGenerator::equal (moments[(size_t) cur].sound, now)) return true;
        for (int i = (int) moments.size(); --i >= 0;)
            if (SoundGenerator::equal (moments[(size_t) i].sound, now)) { cur = i; return true; }
        return false;
    }
    void push (Moment m)
    {
        // varias ediciones seguidas del mismo sonido son un solo momento
        if (m.kind == 'E' && cur >= 0 && cur == (int) moments.size() - 1 && moments.back().kind == 'E') moments.back() = std::move (m);
        else moments.push_back (std::move (m));
        if (moments.size() > 40) moments.erase (moments.begin());
        cur = (int) moments.size() - 1;
    }
    void select (int i) { cur = juce::jlimit (-1, (int) moments.size() - 1, i); }

private:
    std::vector<Moment> moments; int cur = -1;
};
}
