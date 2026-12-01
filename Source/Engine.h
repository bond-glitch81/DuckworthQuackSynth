#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Wavetable.h"

struct EnvParams { float atkInc = 0.01f, holdSamples = 0.f, decCoef = 0.001f, sus = 0.7f, relCoef = 0.001f; };

inline EnvParams makeEnv(float a, float h, float d, float s, float r, double sr)
{
    EnvParams p;
    p.atkInc = 1.f / (juce::jmax(a, 0.0005f) * (float)sr);
    p.holdSamples = h * (float)sr;
    p.decCoef = 1.f - std::exp(-4.6f / (juce::jmax(d, 0.001f) * (float)sr));
    p.sus = s;
    p.relCoef = 1.f - std::exp(-4.6f / (juce::jmax(r, 0.001f) * (float)sr));
    return p;
}

struct Env
{
    enum Stage { Idle, Atk, Hold, Dec, Sus, Rel };
    Stage stage = Idle; float level = 0.f, holdCnt = 0.f;
    void noteOn() { stage = Atk; holdCnt = 0.f; }
    void noteOff() { if (stage != Idle) stage = Rel; }
    float tick(const EnvParams& p)
    {
        switch (stage)
        {
            case Atk: level += p.atkInc; if (level >= 1.f) { level = 1.f; stage = Hold; holdCnt = p.holdSamples; } break;
            case Hold: holdCnt -= 1.f; if (holdCnt <= 0.f) stage = Dec; break;
            case Dec: level += (p.sus - level) * p.decCoef; if (std::abs(level - p.sus) < 1e-4f) { level = p.sus; stage = Sus; } break;
            case Sus: level = p.sus; break;
            case Rel: level -= level * p.relCoef; if (level < 1e-4f) { level = 0.f; stage = Idle; } break;
            default: break;
        }
        return level;
    }
};

// Zero-delay-feedback (TPT) state variable filter.
struct SVF
{
    float s1 = 0.f, s2 = 0.f;
    void reset() { s1 = s2 = 0.f; }
    inline float process(float x, float g, float R2, int type)
    {
        const float hp = (x - (R2 + g) * s1 - s2) / (1.f + R2 * g + g * g);
        const float v1 = g * hp, bp = v1 + s1; s1 = bp + v1;
        const float v2 = g * bp, lp = v2 + s2; s2 = lp + v2;
        return type == 0 ? lp : (type == 1 ? bp * R2 : hp);
    }
};

inline float lfoShape(int shape, double q, float sh)
{
    switch (shape)
    {
        case 0: return (float)std::sin(q * juce::MathConstants<double>::twoPi);
        case 1: return (float)(q < 0.5 ? 4 * q - 1 : 3 - 4 * q);
        case 2: return (float)(2 * q - 1);
        case 3: return q < 0.5 ? 1.f : -1.f;
        default: return sh;
    }
}

struct LfoParams { float rate = 2.f, delayMs = 0.f, smooth = 0.f, phase = 0.f; int shape = 0; };

struct Lfo
{
    double ph = 0.0; float sh = 0.f, sm = 0.f; juce::Random rnd;
    float tick(const LfoParams& p, double sr, double elapsed)
    {
        ph += p.rate / sr;
        if (ph >= 1.0) { ph -= 1.0; sh = rnd.nextFloat() * 2.f - 1.f; }
        double q = ph + p.phase / 360.0; q -= std::floor(q);
        const float v = lfoShape(p.shape, q, sh);
        const float a = juce::jmax(0.001f, (1.f - p.smooth) * (1.f - p.smooth));
        sm += (v - sm) * a;
        const float g = p.delayMs <= 0.f ? 1.f : (float)std::min(1.0, elapsed * 1000.0 / (sr * p.delayMs));
        return sm * g;
    }
};

// Per-block parameter snapshot read by voices.
struct Snap
{
    const Wavetable* tbl[3] {};
    float level[3] {}, semi[3] {}, fine[3] {}, pos[3] {};
    float noise = 0, sub = 0, ring = 0, cutoff = 8000, reso = 0.2f, fltEnvAmt = 0, pitchEnvAmt = 0;
    int filterType = 0;
    EnvParams env[3];
    int modSrc = 0, modTgt = 0; float modAmt = 0;
    LfoParams lfo[3];
    bool mono = false;
};

struct Voice
{
    bool active = false, held = false;
    int note = -1; float vel = 0.f; uint64_t age = 0;
    double ph[3] {}, subPh = 0.0, baseFreq = 440.0;
    Env ampE, fltE, pitE; SVF filt;

    void setNote(int n) { note = n; baseFreq = 440.0 * std::pow(2.0, (n - 69) / 12.0); }
    void start(int n, float v)
    {
        if (!active) { filt.reset(); ph[0] = ph[1] = ph[2] = 0.0; subPh = 0.0; ampE.level = fltE.level = pitE.level = 0.f; }
        setNote(n); vel = v; active = true; held = true;
        ampE.noteOn(); fltE.noteOn(); pitE.noteOn();
    }
    void release() { held = false; ampE.noteOff(); fltE.noteOff(); pitE.noteOff(); }

    float process(const Snap& s, float lfo, double sr, juce::Random& rng)
    {
        const float ae = ampE.tick(s.env[0]), fe = fltE.tick(s.env[1]), pe = pitE.tick(s.env[2]);
        const float lf = lfo * s.modAmt;
        const float pitchSemi = s.pitchEnvAmt * pe + (s.modTgt == 2 ? lf * 12.f : 0.f);
        float o[3];
        for (int k = 0; k < 3; ++k)
        {
            const double f = baseFreq * std::exp2((double)(s.semi[k] + s.fine[k] * 0.01f + pitchSemi) / 12.0);
            const double dt = juce::jmin(f / sr, 0.45);
            ph[k] += dt; if (ph[k] >= 1.0) ph[k] -= 1.0;
            const int mip = Wavetable::mipFor((float)f, (float)sr);
            o[k] = s.tbl[k]->read(s.pos[k] * (float)(s.tbl[k]->numFrames - 1), (float)ph[k], mip);
        }
        subPh += baseFreq * 0.5 / sr; if (subPh >= 1.0) subPh -= 1.0;
        float x = o[0] * s.level[0] + o[1] * s.level[1] + o[2] * s.level[2]
                + (rng.nextFloat() * 2.f - 1.f) * s.noise
                + (float)std::sin(subPh * juce::MathConstants<double>::twoPi) * s.sub
                + o[0] * o[1] * s.ring;
        x *= 0.5f;
        const float oct = s.fltEnvAmt * fe + (s.modTgt == 0 ? lf * 3.f : 0.f);
        const float fc = juce::jlimit(20.f, (float)(sr * 0.45), s.cutoff * std::exp2(oct));
        const float res = juce::jlimit(0.f, 1.f, s.reso + (s.modTgt == 1 ? lf * 0.5f : 0.f));
        const float g = std::tan(juce::MathConstants<float>::pi * fc / (float)sr);
        x = filt.process(x, g, 2.f * (1.f - 0.95f * res), s.filterType);
        float gain = ae * (0.25f + 0.75f * vel);
        if (s.modTgt == 3) gain *= juce::jmax(0.f, 1.f + lf);
        return x * gain;
    }
};
