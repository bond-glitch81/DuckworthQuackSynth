#pragma once
#include <vector>
#include <utility>

// Wave idx: 0 Sine 1 Saw 2 Square 3 Triangle 4 Wavetable. Unlisted params use defaults.
struct Preset { const char* name; const char* desc; std::vector<std::pair<const char*, float>> v; };

inline const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> p = {
        { "Quackadelic Dreams", "Bouncy leads & lush pads",
          { { "osc1level", 0.6f }, { "osc2fine", 9.f }, { "osc3level", 0.3f }, { "cutoff", 3500.f }, { "reso", 0.3f },
            { "fenvamt", 2.5f }, { "ampA", 0.02f }, { "ampR", 0.8f }, { "fltD", 0.5f }, { "fltS", 0.3f },
            { "lfo1rate", 4.f }, { "modamt", 0.25f }, { "chorus", 0.5f }, { "delay", 0.3f }, { "reverb", 0.4f },
            { "ampS", 0.6f } } },
        { "Pond Bass", "Mono sub-heavy bass",
          { { "polymode", 1.f }, { "osc1wave", 1.f }, { "osc2wave", 2.f }, { "osc2semi", -12.f }, { "osc2fine", 0.f },
            { "osc3level", 0.f }, { "sub", 0.6f }, { "cutoff", 600.f }, { "reso", 0.35f }, { "fenvamt", 3.f },
            { "fltD", 0.25f }, { "fltS", 0.2f }, { "ampA", 0.001f }, { "ampR", 0.15f }, { "distort", 0.25f } } },
        { "Mallard Pluck", "Short plucks with echo",
          { { "osc1wave", 2.f }, { "osc2wave", 3.f }, { "osc2semi", 12.f }, { "osc2fine", 3.f }, { "osc3level", 0.f },
            { "cutoff", 1500.f }, { "reso", 0.25f }, { "fenvamt", 3.5f }, { "fltD", 0.3f }, { "fltS", 0.f },
            { "ampD", 0.35f }, { "ampS", 0.f }, { "ampR", 0.2f }, { "delay", 0.35f }, { "reverb", 0.2f } } },
        { "Marsh Pad", "Slow, wide, wobbly pad",
          { { "osc1wave", 1.f }, { "osc1level", 0.5f }, { "osc2fine", 12.f }, { "osc3level", 0.2f },
            { "ampA", 1.2f }, { "ampR", 2.5f }, { "ampS", 0.9f }, { "cutoff", 1800.f }, { "reso", 0.15f },
            { "fenvamt", 1.f }, { "fltA", 1.5f }, { "lfo1rate", 0.3f }, { "modamt", 0.3f },
            { "chorus", 0.7f }, { "reverb", 0.6f } } },
        { "Init Duck", "Plain starting point",
          { { "osc2level", 0.f }, { "osc3level", 0.f }, { "fenvamt", 0.f }, { "cutoff", 20000.f }, { "reso", 0.f } } },
    };
    return p;
}
