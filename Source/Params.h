#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Parameter IDs: osc1wave/level/semi/fine/pos, ampA/H/D/S/R (amp|flt|pit),
// lfo1rate/delay/smooth/phase/shape, noise, sub, ring, cutoff, reso, ftype, fenvamt,
// penvamt, modsrc, modtgt, modamt, chorus, delay, reverb, distort, fxmix, volume, polymode
inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto F = [&p](const String& id, const String& nm, float lo, float hi, float def, float skew = 1.f)
    { p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{ id, 1 }, nm,
                  NormalisableRange<float>(lo, hi, 0.0001f, skew), def)); };
    auto C = [&p](const String& id, const String& nm, const StringArray& ch, int def)
    { p.push_back(std::make_unique<AudioParameterChoice>(ParameterID{ id, 1 }, nm, ch, def)); };

    const StringArray waves{ "Sine", "Saw", "Square", "Triangle", "Wavetable" };
    const float lv[3] = { 0.8f, 0.5f, 0.3f };
    for (int i = 0; i < 3; ++i)
    {
        const String n(i + 1);
        C("osc" + n + "wave", "Osc " + n + " Wave", waves, i == 1 ? 1 : (i == 2 ? 4 : 0));
        F("osc" + n + "level", "Osc " + n + " Level", 0.f, 1.f, lv[i]);
        F("osc" + n + "semi", "Osc " + n + " Semi", -24.f, 24.f, 0.f);
        F("osc" + n + "fine", "Osc " + n + " Fine", -100.f, 100.f, i == 1 ? 7.f : 0.f);
        F("osc" + n + "pos", "Osc " + n + " Position", 0.f, 1.f, 0.f);
    }
    F("noise", "Noise", 0.f, 1.f, 0.f);
    F("sub", "Sub", 0.f, 1.f, 0.f);
    F("ring", "Ring Mod", 0.f, 1.f, 0.f);

    F("cutoff", "Cutoff", 20.f, 20000.f, 8000.f, 0.3f);
    F("reso", "Resonance", 0.f, 1.f, 0.2f);
    C("ftype", "Filter Type", { "LP", "BP", "HP" }, 0);
    F("fenvamt", "Filter Env Amount", -6.f, 6.f, 2.f);
    F("penvamt", "Pitch Env Amount", -24.f, 24.f, 0.f);

    const char* en[3] = { "amp", "flt", "pit" };
    for (int e = 0; e < 3; ++e)
    {
        const String n(en[e]);
        F(n + "A", n + " Attack", 0.001f, 10.f, 0.005f, 0.3f);
        F(n + "H", n + " Hold", 0.f, 5.f, 0.f, 0.4f);
        F(n + "D", n + " Decay", 0.001f, 10.f, 0.35f, 0.3f);
        F(n + "S", n + " Sustain", 0.f, 1.f, e == 2 ? 0.f : 0.7f);
        F(n + "R", n + " Release", 0.001f, 10.f, 0.3f, 0.3f);
    }
    for (int i = 0; i < 3; ++i)
    {
        const String n(i + 1);
        F("lfo" + n + "rate", "LFO " + n + " Rate", 0.01f, 30.f, 2.f, 0.4f);
        F("lfo" + n + "delay", "LFO " + n + " Delay", 0.f, 2000.f, 0.f, 0.4f);
        F("lfo" + n + "smooth", "LFO " + n + " Smooth", 0.f, 1.f, 0.f);
        F("lfo" + n + "phase", "LFO " + n + " Phase", 0.f, 360.f, 0.f);
        C("lfo" + n + "shape", "LFO " + n + " Shape", { "Sine", "Triangle", "Saw", "Square", "S&H" }, 0);
    }
    C("modsrc", "Mod Source", { "LFO 1", "LFO 2", "LFO 3" }, 0);
    C("modtgt", "Mod Target", { "Cutoff", "Resonance", "Pitch", "Level" }, 0);
    F("modamt", "Mod Amount", -1.f, 1.f, 0.f);

    F("chorus", "Chorus", 0.f, 1.f, 0.f);
    F("delay", "Delay", 0.f, 1.f, 0.f);
    F("reverb", "Reverb", 0.f, 1.f, 0.f);
    F("distort", "Distort", 0.f, 1.f, 0.f);
    F("fxmix", "FX Mix", 0.f, 1.f, 1.f);
    F("volume", "Volume", -60.f, 6.f, -6.f);
    C("polymode", "Poly/Mono", { "Poly", "Mono" }, 0);

    return { std::make_move_iterator(p.begin()), std::make_move_iterator(p.end()) };
}
