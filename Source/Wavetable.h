#pragma once
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <memory>
#include <vector>

// Band-limited wavetable: N=2048 samples/frame, 10 mip levels (each halves the max harmonic).
struct Wavetable
{
    static constexpr int N = 2048, Mips = 10;
    int numFrames = 0;
    std::vector<float> data; // [frame][mip][N+1]

    static int mipFor(float freq, float sr)
    {
        const float maxH = 0.5f * sr / juce::jmax(freq, 1.f);
        int m = 0;
        while (m < Mips - 1 && (1024 >> m) > maxH) ++m;
        return m;
    }

    const float* ptr(int f, int m) const { return &data[((size_t)f * Mips + m) * (N + 1)]; }

    float read(float frame, float phase, int mip) const
    {
        const int f0 = juce::jlimit(0, numFrames - 1, (int)frame);
        const int f1 = juce::jmin(f0 + 1, numFrames - 1);
        const float ff = frame - (float)f0;
        const float* a = ptr(f0, mip);
        const float* b = ptr(f1, mip);
        const float pos = phase * N;
        const int i = juce::jlimit(0, N - 1, (int)pos);
        const float fr = pos - (float)i;
        const float va = a[i] + (a[i + 1] - a[i]) * fr;
        if (f1 == f0) return va;
        const float vb = b[i] + (b[i + 1] - b[i]) * fr;
        return va + (vb - va) * ff;
    }

    void build(const std::vector<std::vector<float>>& frames)
    {
        numFrames = (int)frames.size();
        data.assign((size_t)numFrames * Mips * (N + 1), 0.f);
        juce::dsp::FFT fft(11);
        std::vector<float> spec(2 * N), tmp(2 * N);
        for (int f = 0; f < numFrames; ++f)
        {
            std::fill(spec.begin(), spec.end(), 0.f);
            std::copy(frames[(size_t)f].begin(), frames[(size_t)f].begin() + N, spec.begin());
            fft.performRealOnlyForwardTransform(spec.data(), true);
            spec[0] = 0.f; spec[1] = 0.f; // remove DC
            float peak = 1e-6f;
            for (int m = 0; m < Mips; ++m)
            {
                tmp = spec;
                const int maxH = 1024 >> m;
                for (int k = maxH + 1; k <= N / 2; ++k) { tmp[(size_t)(2 * k)] = 0.f; tmp[(size_t)(2 * k + 1)] = 0.f; }
                fft.performRealOnlyInverseTransform(tmp.data());
                float* dst = &data[((size_t)f * Mips + m) * (N + 1)];
                std::copy(tmp.begin(), tmp.begin() + N, dst);
                if (m == 0) for (int i = 0; i < N; ++i) peak = juce::jmax(peak, std::abs(dst[i]));
                dst[N] = dst[0];
            }
            const float g = 1.f / peak;
            for (int m = 0; m < Mips; ++m)
            {
                float* dst = &data[((size_t)f * Mips + m) * (N + 1)];
                for (int i = 0; i <= N; ++i) dst[i] *= g;
            }
        }
    }

    static std::shared_ptr<Wavetable> fromFrames(const std::vector<std::vector<float>>& fr)
    {
        auto w = std::make_shared<Wavetable>();
        w->build(fr);
        return w;
    }

    // 0 sine, 1 saw, 2 square, 3 triangle, 4 default "formant-ish" additive table
    static std::shared_ptr<Wavetable> makeShape(int type)
    {
        std::vector<float> v(N);
        juce::Random rng(42);
        if (type == 4)
        {
            for (int h = 1; h <= 64; ++h)
            {
                const double amp = (0.4 + 0.6 * rng.nextDouble()) / std::pow((double)h, 0.9);
                const double ph = rng.nextDouble() * juce::MathConstants<double>::twoPi;
                for (int i = 0; i < N; ++i)
                    v[(size_t)i] += (float)(amp * std::sin(juce::MathConstants<double>::twoPi * h * i / N + ph));
            }
        }
        else for (int i = 0; i < N; ++i)
        {
            const double p = (double)i / N;
            switch (type)
            {
                case 0: v[(size_t)i] = (float)std::sin(juce::MathConstants<double>::twoPi * p); break;
                case 1: v[(size_t)i] = (float)(2.0 * p - 1.0); break;
                case 2: v[(size_t)i] = p < 0.5 ? 1.f : -1.f; break;
                default: v[(size_t)i] = (float)(p < 0.25 ? 4 * p : (p < 0.75 ? 2 - 4 * p : 4 * p - 4)); break;
            }
        }
        return fromFrames({ v });
    }

    // Serum-style wavetable .wav: multiples of 2048 samples = frames; otherwise one cycle.
    static std::shared_ptr<Wavetable> loadWav(const juce::File& file)
    {
        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> rd(fm.createReaderFor(file));
        if (rd == nullptr || rd->lengthInSamples < 64) return nullptr;
        const int len = (int)juce::jmin<juce::int64>(rd->lengthInSamples, (juce::int64)N * 256);
        juce::AudioBuffer<float> buf(1, len);
        rd->read(&buf, 0, len, 0, true, false);
        const float* d = buf.getReadPointer(0);
        std::vector<std::vector<float>> frames;
        if (len >= N && len % N == 0)
            for (int f = 0; f < len / N; ++f) frames.emplace_back(d + f * N, d + (f + 1) * N);
        else
        {
            std::vector<float> fr(N);
            for (int i = 0; i < N; ++i)
            {
                const double pos = (double)i * len / N;
                const int a = (int)pos, c = (a + 1) % len;
                const float t = (float)(pos - a);
                fr[(size_t)i] = d[a] + (d[c] - d[a]) * t;
            }
            frames.push_back(std::move(fr));
        }
        return fromFrames(frames);
    }
};
