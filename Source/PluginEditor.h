#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#if DUCK_OPENGL
 #include <juce_opengl/juce_opengl.h>
#endif
#include "PluginProcessor.h"

struct DuckLNF : juce::LookAndFeel_V4
{
    DuckLNF();
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawLinearSlider(juce::Graphics&, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
};

class DuckworthEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DuckworthEditor(DuckworthProcessor&);
    ~DuckworthEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    using Rect = juce::Rectangle<int>;
    float sc() const { return (float)getWidth() / 1536.f; }
    Rect R(int x, int y, int w, int h) const;
    Rect R(Rect r) const { return R(r.getX(), r.getY(), r.getWidth(), r.getHeight()); }
    void timerCallback() override;

    struct Knob
    {
        juce::Slider s; juce::Label l; std::unique_ptr<juce::SliderParameterAttachment> att;
        void init(juce::Component& parent, const juce::String& name, juce::Colour c);
        void attach(juce::RangedAudioParameter* p) { att.reset(); att = std::make_unique<juce::SliderParameterAttachment>(*p, s); }
        void place(const Rect& slider, const Rect& label) { s.setBounds(slider); l.setBounds(label); }
    };
    struct DrawBox : juce::Component
    {
        std::function<void(juce::Graphics&, juce::Rectangle<float>)> fn;
        void paint(juce::Graphics& g) override { if (fn) fn(g, getLocalBounds().toFloat()); }
    };

    void place(Knob& k, int cx, int cy, int d, int labelY, int labelW = 90);
    void retargetEnv();
    void retargetLfo();
    void showPreset();
    void addTab(juce::TextButton& b, const juce::String& text, int group);
    juce::RangedAudioParameter* par(const juce::String& id) { return proc.apvts.getParameter(id); }
    float rv(const juce::String& id) { return proc.apvts.getRawParameterValue(id)->load(); }

    void drawWave(juce::Graphics&, juce::Rectangle<float>, int osc, juce::Colour);
    void drawEnv(juce::Graphics&, juce::Rectangle<float>);
    void drawLfo(juce::Graphics&, juce::Rectangle<float>);
    void drawFilter(juce::Graphics&, juce::Rectangle<float>);
    void drawMeter(juce::Graphics&, juce::Rectangle<float>);

    DuckworthProcessor& proc;
    DuckLNF lnf;
#if DUCK_OPENGL
    juce::OpenGLContext gl;
#endif
    Knob oscLevel[3], mixOsc[3], noiseK, subK, ringK, cutoffK, resoK, env[5], envAmt, lfoK[4], fxK[4], modAmtK, volumeK;
    juce::Slider fxMix;
    std::unique_ptr<juce::SliderParameterAttachment> fxMixAtt;
    juce::ComboBox oscWave[3], modSrc, modTgt;
    std::unique_ptr<juce::ComboBoxParameterAttachment> oscWaveAtt[3], modSrcAtt, modTgtAtt;
    juce::TextButton tabMain, tabFx, tabMatrix, tabArp;
    juce::TextButton envTabB[3], lfoTabB[3], ftB[3], polyB, monoB;
    juce::TextButton prevB, nextB, saveB, menuB, infoB;
    juce::Label presetL, descL;
    std::unique_ptr<juce::ParameterAttachment> ftAtt, polyAtt;
    DrawBox oscScope[3], envView, lfoView, filterView, meterView;
    juce::MidiKeyboardComponent keyboard;
    std::unique_ptr<juce::FileChooser> chooser;
    int envTab = 0, lfoTab = 0;
    float meterSmooth = 0.f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DuckworthEditor)
};
