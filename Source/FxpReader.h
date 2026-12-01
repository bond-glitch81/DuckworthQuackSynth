#pragma once
#include <juce_core/juce_core.h>
#include <cstring>

// Reads the VST2 .fxp *container* (big-endian) used by Serum 1 presets.
// NOTE: Serum's chunk payload is a proprietary binary blob. Mapping it onto this
// synth's parameters is NOT implemented - this only exposes the header + raw chunk.
struct FxpContents
{
    juce::String pluginId, name;
    int fxVersion = 0;
    bool isChunk = false;
    juce::MemoryBlock chunk;
    std::vector<float> params;
};

inline bool readFxp(const juce::File& f, FxpContents& out)
{
    juce::MemoryBlock mb;
    if (!f.loadFileAsData(mb) || mb.getSize() < 60) return false;
    auto* d = static_cast<const uint8_t*>(mb.getData());
    auto be32 = [&](size_t o) { return ((uint32_t)d[o] << 24) | ((uint32_t)d[o + 1] << 16) | ((uint32_t)d[o + 2] << 8) | d[o + 3]; };
    auto tag = [&](size_t o) { return juce::String::fromUTF8((const char*)d + o, 4); };
    if (tag(0) != "CcnK") return false;
    const auto magic = tag(8);
    out.pluginId = tag(16);
    out.fxVersion = (int)be32(20);
    out.name = juce::String::fromUTF8((const char*)d + 28, 28);
    if (magic == "FPCh")
    {
        const size_t sz = be32(56);
        if (sz + 60 > mb.getSize()) return false;
        out.isChunk = true;
        out.chunk.replaceAll(d + 60, sz);
        return true;
    }
    if (magic == "FxCk")
    {
        const size_t n = be32(24);
        if (56 + n * 4 > mb.getSize()) return false;
        for (size_t i = 0; i < n; ++i) { uint32_t b = be32(56 + i * 4); float v; std::memcpy(&v, &b, 4); out.params.push_back(v); }
        return true;
    }
    return false;
}
