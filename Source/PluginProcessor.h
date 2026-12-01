#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include "Params.h"
#include "Wavetable.h"
#include "Engine.h"
#include "Presets.h"

class DuckworthProcessor : public juce::AudioProcessor
{
public:
    DuckworthProcessor();
    ~DuckworthProcessor() override = default;

    void prepareToPlay(double sr, int block) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override
    { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Duckworth Quack Synth"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // message-thread API
    bool loadWavetable(int osc, const juce::File& f, bool selectOsc = true);
    void applyPreset(int idx);
    void savePresetFile(const juce::File& f);
    bool loadPresetFile(const juce::File& f);
    std::shared_ptr<const Wavetable> displayTable(int osc);

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    std::atomic<float> meter { 0.f };
    int currentPreset = 0;
    juce::String presetName, presetDesc;

private:
    struct Raw
    {
        std::atomic<float>* osc[3][5] {}; std::atomic<float>* env[3][5] {}; std::atomic<float>* lfo[3][5] {};
        std::atomic<float> *noise {}, *sub {}, *ring {}, *cutoff {}, *reso {}, *ftype {}, *fenv {}, *penv {},
            *modsrc {}, *modtgt {}, *modamt {}, *chorus {}, *delay {}, *reverb {}, *distort {}, *fxmix {},
            *volume {}, *poly {};
    } raw;

    void snapshot();
    void render(int a, int b);
    void handleMidi(const juce::MidiMessage&);
    void noteOn(int note, float vel);
    void noteOff(int note);

    double sr = 44100.0;
    Snap snap;
    std::array<Voice, 16> voices;
    std::array<Lfo, 3> lfos;
    std::vector<float> mono, lfoBuf[3];
    std::vector<int> noteStack;
    uint64_t ageCounter = 0;
    double lfoElapsed = 0.0;
    juce::Random rng;

    std::array<std::shared_ptr<Wavetable>, 5> shapes;
    std::shared_ptr<Wavetable> userWt[3], localWt[3];
    juce::String userWtPath[3];
    juce::SpinLock wtLock;

    juce::dsp::Chorus<float> chorus;
    juce::Reverb reverb;
    std::vector<float> dlyL, dlyR; int dlyW = 0, dlySamples = 1;
    juce::SmoothedValue<float> vol;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DuckworthProcessor)
};
