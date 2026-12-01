#include <algorithm>
#include <limits>
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace juce;

DuckworthProcessor::DuckworthProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", createLayout())
{
    for (int i = 0; i < 5; ++i) shapes[(size_t)i] = Wavetable::makeShape(i);
    for (int i = 0; i < 3; ++i) userWt[i] = localWt[i] = shapes[4];

    auto P = [this](const String& id) { return apvts.getRawParameterValue(id); };
    const char* oc[5] = { "wave", "level", "semi", "fine", "pos" };
    const char* lc[5] = { "rate", "delay", "smooth", "phase", "shape" };
    const char* en[3] = { "amp", "flt", "pit" };
    const char* ek[5] = { "A", "H", "D", "S", "R" };
    for (int i = 0; i < 3; ++i)
        for (int k = 0; k < 5; ++k)
        {
            raw.osc[i][k] = P("osc" + String(i + 1) + oc[k]);
            raw.lfo[i][k] = P("lfo" + String(i + 1) + lc[k]);
            raw.env[i][k] = P(String(en[i]) + ek[k]);
        }
    raw.noise = P("noise"); raw.sub = P("sub"); raw.ring = P("ring"); raw.cutoff = P("cutoff"); raw.reso = P("reso");
    raw.ftype = P("ftype"); raw.fenv = P("fenvamt"); raw.penv = P("penvamt"); raw.modsrc = P("modsrc");
    raw.modtgt = P("modtgt"); raw.modamt = P("modamt"); raw.chorus = P("chorus"); raw.delay = P("delay");
    raw.reverb = P("reverb"); raw.distort = P("distort"); raw.fxmix = P("fxmix"); raw.volume = P("volume");
    raw.poly = P("polymode");
    applyPreset(0);
}

void DuckworthProcessor::prepareToPlay(double newSr, int block)
{
    sr = newSr;
    mono.assign((size_t)block, 0.f);
    for (auto& l : lfoBuf) l.assign((size_t)block, 0.f);
    for (auto& v : voices) v = Voice();
    noteStack.clear();
    dsp::ProcessSpec spec { sr, (uint32)block, 2 };
    chorus.prepare(spec);
    chorus.setRate(0.8f); chorus.setDepth(0.35f); chorus.setCentreDelay(7.f); chorus.setFeedback(0.f);
    reverb.setSampleRate(sr);
    const int len = (int)(sr * 1.0) + 1;
    dlyL.assign((size_t)len, 0.f); dlyR.assign((size_t)len, 0.f);
    dlyW = 0; dlySamples = (int)(0.375 * sr);
    vol.reset(sr, 0.02);
    vol.setCurrentAndTargetValue(Decibels::decibelsToGain(raw.volume->load()));
}

void DuckworthProcessor::snapshot()
{
    Snap& s = snap;
    for (int i = 0; i < 3; ++i)
    {
        const int w = juce::jlimit(0, 4, (int)raw.osc[i][0]->load());
        const Wavetable* t = w < 4 ? shapes[(size_t)w].get() : localWt[i].get();
        s.tbl[i] = t != nullptr ? t : shapes[0].get();
        s.level[i] = raw.osc[i][1]->load(); s.semi[i] = raw.osc[i][2]->load();
        s.fine[i] = raw.osc[i][3]->load(); s.pos[i] = raw.osc[i][4]->load();
        s.env[i] = makeEnv(raw.env[i][0]->load(), raw.env[i][1]->load(), raw.env[i][2]->load(),
                           raw.env[i][3]->load(), raw.env[i][4]->load(), sr);
        s.lfo[i].rate = raw.lfo[i][0]->load(); s.lfo[i].delayMs = raw.lfo[i][1]->load();
        s.lfo[i].smooth = raw.lfo[i][2]->load(); s.lfo[i].phase = raw.lfo[i][3]->load();
        s.lfo[i].shape = (int)raw.lfo[i][4]->load();
    }
    s.noise = raw.noise->load(); s.sub = raw.sub->load(); s.ring = raw.ring->load();
    s.cutoff = raw.cutoff->load(); s.reso = raw.reso->load(); s.filterType = (int)raw.ftype->load();
    s.fltEnvAmt = raw.fenv->load(); s.pitchEnvAmt = raw.penv->load();
    s.modSrc = (int)raw.modsrc->load(); s.modTgt = (int)raw.modtgt->load(); s.modAmt = raw.modamt->load();
    s.mono = raw.poly->load() > 0.5f;
}

void DuckworthProcessor::noteOn(int note, float vel)
{
    bool any = false;
    for (auto& v : voices) any = any || v.active;
    if (!any) lfoElapsed = 0.0;
    ++ageCounter;
    if (snap.mono)
    {
        noteStack.erase(std::remove(noteStack.begin(), noteStack.end(), note), noteStack.end());
        noteStack.push_back(note);
        auto& v = voices[0];
        const bool legato = v.active && v.ampE.stage != Env::Rel && v.ampE.stage != Env::Idle;
        if (legato) { v.setNote(note); v.vel = vel; } else v.start(note, vel);
        v.age = ageCounter;
        return;
    }
    Voice* t = nullptr;
    for (auto& v : voices) if (v.active && v.note == note) { t = &v; break; }
    if (t == nullptr) for (auto& v : voices) if (!v.active) { t = &v; break; }
    if (t == nullptr)
    {
        uint64_t best = std::numeric_limits<uint64_t>::max();
        for (auto& v : voices)
        {
            const uint64_t key = (v.ampE.stage == Env::Rel ? 0ull : (1ull << 62)) + v.age;
            if (key < best) { best = key; t = &v; }
        }
    }
    t->start(note, vel); t->age = ageCounter;
}

void DuckworthProcessor::noteOff(int note)
{
    if (snap.mono)
    {
        const bool wasTop = !noteStack.empty() && noteStack.back() == note;
        noteStack.erase(std::remove(noteStack.begin(), noteStack.end(), note), noteStack.end());
        if (noteStack.empty()) voices[0].release();
        else if (wasTop) voices[0].setNote(noteStack.back());
        return;
    }
    for (auto& v : voices) if (v.active && v.held && v.note == note) v.release();
}

void DuckworthProcessor::handleMidi(const MidiMessage& m)
{
    if (m.isNoteOn()) noteOn(m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff()) noteOff(m.getNoteNumber());
    else if (m.isAllNotesOff() || m.isAllSoundOff()) { for (auto& v : voices) v.active = false; noteStack.clear(); }
}

void DuckworthProcessor::render(int a, int b)
{
    if (b <= a) return;
    for (int i = a; i < b; ++i)
    {
        lfoElapsed += 1.0;
        for (int k = 0; k < 3; ++k) lfoBuf[k][(size_t)i] = lfos[(size_t)k].tick(snap.lfo[k], sr, lfoElapsed);
    }
    const auto& lb = lfoBuf[juce::jlimit(0, 2, snap.modSrc)];
    for (auto& v : voices)
    {
        if (!v.active) continue;
        for (int i = a; i < b; ++i) mono[(size_t)i] += v.process(snap, lb[(size_t)i], sr, rng);
        if (v.ampE.stage == Env::Idle) v.active = false;
    }
}

void DuckworthProcessor::processBlock(AudioBuffer<float>& buf, MidiBuffer& midi)
{
    ScopedNoDenormals nd;
    const int n = buf.getNumSamples();
    buf.clear();
    keyboardState.processNextMidiBuffer(midi, 0, n, true);
    if (n > (int)mono.size()) { mono.assign((size_t)n, 0.f); for (auto& l : lfoBuf) l.assign((size_t)n, 0.f); }
    {
        const SpinLock::ScopedTryLockType l(wtLock);
        if (l.isLocked()) for (int i = 0; i < 3; ++i) localWt[i] = userWt[i];
    }
    snapshot();
    std::fill(mono.begin(), mono.begin() + n, 0.f);
    int pos = 0;
    for (const auto meta : midi)
    {
        const int ev = juce::jlimit(0, n, meta.samplePosition);
        render(pos, ev); pos = ev;
        handleMidi(meta.getMessage());
    }
    render(pos, n);

    float* L = buf.getWritePointer(0);
    float* R = buf.getWritePointer(1);
    const float distAmt = raw.distort->load(), chorusAmt = raw.chorus->load();
    const float dlyAmt = raw.delay->load(), revAmt = raw.reverb->load(), fx = raw.fxmix->load();
    const float drive = 1.f + distAmt * 25.f;
    for (int i = 0; i < n; ++i)
    {
        const float x = mono[(size_t)i];
        const float y = x * (1.f - distAmt) + std::tanh(x * drive) * 0.7f * distAmt;
        L[i] = R[i] = y;
    }
    if (chorusAmt > 0.001f)
    {
        chorus.setMix(chorusAmt);
        dsp::AudioBlock<float> blk(buf);
        dsp::ProcessContextReplacing<float> ctx(blk);
        chorus.process(ctx);
    }
    {
        const int len = (int)dlyL.size();
        const float fb = 0.42f;
        for (int i = 0; i < n; ++i)
        {
            const int r = (dlyW - dlySamples + len) % len;
            const float yl = dlyL[(size_t)r], yr = dlyR[(size_t)r];
            dlyL[(size_t)dlyW] = (L[i] + R[i]) * 0.5f + yr * fb;   // ping-pong
            dlyR[(size_t)dlyW] = yl * fb;
            L[i] += yl * dlyAmt; R[i] += yr * dlyAmt;
            dlyW = (dlyW + 1) % len;
        }
    }
    if (revAmt > 0.001f)
    {
        Reverb::Parameters rp;
        rp.roomSize = 0.75f; rp.damping = 0.5f; rp.width = 1.f; rp.freezeMode = 0.f;
        rp.wetLevel = revAmt * 0.5f; rp.dryLevel = 1.f - revAmt * 0.3f;
        reverb.setParameters(rp);
        reverb.processStereo(L, R, n);
    }
    vol.setTargetValue(Decibels::decibelsToGain(raw.volume->load()));
    float peak = 0.f;
    for (int i = 0; i < n; ++i)
    {
        const float g = vol.getNextValue();
        const float d = mono[(size_t)i];
        L[i] = juce::jlimit(-1.f, 1.f, (d + (L[i] - d) * fx) * g);
        R[i] = juce::jlimit(-1.f, 1.f, (d + (R[i] - d) * fx) * g);
        peak = juce::jmax(peak, std::abs(L[i]), std::abs(R[i]));
    }
    float old = meter.load();
    while (peak > old && !meter.compare_exchange_weak(old, peak)) {}
}

bool DuckworthProcessor::loadWavetable(int osc, const File& f, bool selectOsc)
{
    auto t = Wavetable::loadWav(f);
    if (t == nullptr) return false;
    { const SpinLock::ScopedLockType l(wtLock); userWt[osc] = t; }
    userWtPath[osc] = f.getFullPathName();
    if (selectOsc) if (auto* p = apvts.getParameter("osc" + String(osc + 1) + "wave")) p->setValueNotifyingHost(p->convertTo0to1(4.f));
    return true;
}

std::shared_ptr<const Wavetable> DuckworthProcessor::displayTable(int osc)
{
    const int w = juce::jlimit(0, 4, (int)raw.osc[osc][0]->load());
    if (w < 4) return shapes[(size_t)w];
    const SpinLock::ScopedLockType l(wtLock);
    return userWt[osc];
}

void DuckworthProcessor::applyPreset(int idx)
{
    const auto& ps = factoryPresets();
    const int n = (int)ps.size();
    idx = ((idx % n) + n) % n;
    currentPreset = idx;
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*>(p)) r->setValueNotifyingHost(r->getDefaultValue());
    for (auto& kv : ps[(size_t)idx].v)
        if (auto* r = apvts.getParameter(kv.first)) r->setValueNotifyingHost(r->convertTo0to1(kv.second));
    presetName = ps[(size_t)idx].name; presetDesc = ps[(size_t)idx].desc;
}

void DuckworthProcessor::savePresetFile(const File& f)
{
    auto st = apvts.copyState();
    for (int i = 0; i < 3; ++i) if (userWtPath[i].isNotEmpty()) st.setProperty("wt" + String(i), userWtPath[i], nullptr);
    if (auto xml = st.createXml()) xml->writeTo(f);
}

bool DuckworthProcessor::loadPresetFile(const File& f)
{
    if (auto xml = parseXML(f))
        if (xml->hasTagName(apvts.state.getType()))
        {
            apvts.replaceState(ValueTree::fromXml(*xml));
            for (int i = 0; i < 3; ++i)
            {
                File wf(apvts.state.getProperty("wt" + String(i)).toString());
                if (wf.existsAsFile()) loadWavetable(i, wf, false);
            }
            presetName = f.getFileNameWithoutExtension(); presetDesc = "User preset";
            return true;
        }
    return false;
}

void DuckworthProcessor::getStateInformation(MemoryBlock& dest)
{
    auto st = apvts.copyState();
    for (int i = 0; i < 3; ++i) if (userWtPath[i].isNotEmpty()) st.setProperty("wt" + String(i), userWtPath[i], nullptr);
    st.setProperty("presetName", presetName, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary(*xml, dest);
}

void DuckworthProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType()))
        {
            apvts.replaceState(ValueTree::fromXml(*xml));
            for (int i = 0; i < 3; ++i)
            {
                File wf(apvts.state.getProperty("wt" + String(i)).toString());
                if (wf.existsAsFile()) loadWavetable(i, wf, false);
            }
            presetName = apvts.state.getProperty("presetName", "Custom").toString();
            presetDesc = {};
        }
}

AudioProcessorEditor* DuckworthProcessor::createEditor() { return new DuckworthEditor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DuckworthProcessor(); }
