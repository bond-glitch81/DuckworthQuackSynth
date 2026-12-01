#include "PluginEditor.h"
#include <BinaryData.h>
using namespace juce;

namespace
{
    const Colour cOrange(0xfff5a31a), cPink(0xffec2a8f), cTeal(0xff1ec0d6), cPurple(0xffa94cf7), cLime(0xff94d11f),
                 cCyan(0xff35e0ff), cGreen(0xff4cff3a), cViolet(0xffb54dff), cYellow(0xffffd21f);
    Font F(float h, int style = Font::bold) { return Font(FontOptions(h, style)); }
}

DuckLNF::DuckLNF()
{
    setColour(TextButton::buttonColourId, Colour(0xff2a2430));
    setColour(TextButton::buttonOnColourId, cYellow);
    setColour(TextButton::textColourOffId, Colours::white);
    setColour(TextButton::textColourOnId, Colours::black);
    setColour(ComboBox::backgroundColourId, Colour(0xff1d1822));
    setColour(ComboBox::textColourId, Colours::white);
    setColour(ComboBox::outlineColourId, Colour(0x55ffffff));
}

void DuckLNF::drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s)
{
    const auto b = Rectangle<float>((float)x, (float)y, (float)w, (float)h).reduced(2.f);
    const float r = jmin(b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const auto col = s.findColour(Slider::rotarySliderFillColourId);
    g.setGradientFill(ColourGradient(Colour(0xff55555c), c.x, c.y - r, Colour(0xff141418), c.x, c.y + r, false));
    g.fillEllipse(c.x - r * 0.78f, c.y - r * 0.78f, r * 1.56f, r * 1.56f);
    g.setColour(Colours::black.withAlpha(0.7f));
    g.drawEllipse(c.x - r * 0.78f, c.y - r * 0.78f, r * 1.56f, r * 1.56f, 1.5f);
    const float ang = a0 + pos * (a1 - a0);
    Path track; track.addCentredArc(c.x, c.y, r * 0.93f, r * 0.93f, 0.f, a0, a1, true);
    g.setColour(col.withAlpha(0.2f)); g.strokePath(track, PathStrokeType(r * 0.13f));
    Path val; val.addCentredArc(c.x, c.y, r * 0.93f, r * 0.93f, 0.f, a0, ang, true);
    g.setColour(col); g.strokePath(val, PathStrokeType(r * 0.13f));
    Path p; p.addRoundedRectangle(-1.8f, -r * 0.72f, 3.6f, r * 0.4f, 1.5f);
    g.setColour(col.brighter(0.5f));
    g.fillPath(p, AffineTransform::rotation(ang).translated(c.x, c.y));
}

void DuckLNF::drawLinearSlider(Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle, Slider&)
{
    const auto b = Rectangle<float>((float)x, (float)y, (float)w, (float)h);
    const auto tr = b.withSizeKeepingCentre(b.getWidth(), b.getHeight() * 0.35f);
    g.setColour(Colour(0xff0d0b10)); g.fillRoundedRectangle(tr, 6.f);
    g.setGradientFill(ColourGradient(cLime.darker(), tr.getX(), 0.f, cYellow, pos, 0.f, false));
    g.fillRoundedRectangle(tr.withRight(pos), 6.f);
    g.setColour(Colour(0xffb8b8c0));
    g.fillRoundedRectangle(Rectangle<float>(pos - 9.f, b.getY(), 18.f, b.getHeight()), 4.f);
}

void DuckworthEditor::Knob::init(Component& parent, const String& name, Colour c)
{
    s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(Slider::NoTextBox, true, 0, 0);
    s.setRotaryParameters(MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
    s.setColour(Slider::rotarySliderFillColourId, c);
    s.setPopupDisplayEnabled(true, true, &parent);
    l.setText(name, dontSendNotification);
    l.setJustificationType(Justification::centred);
    l.setFont(F(15.f));
    l.setColour(Label::textColourId, Colours::white);
    l.setColour(Label::backgroundColourId, Colour(0x88000000));
    l.setInterceptsMouseClicks(false, false);
    parent.addAndMakeVisible(s); parent.addAndMakeVisible(l);
}

DuckworthEditor::Rect DuckworthEditor::R(int x, int y, int w, int h) const
{
    const float s = sc();
    return { roundToInt(x * s), roundToInt(y * s), roundToInt(w * s), roundToInt(h * s) };
}

void DuckworthEditor::addTab(TextButton& b, const String& text, int group)
{
    b.setButtonText(text);
    b.setClickingTogglesState(true);
    b.setRadioGroupId(group);
    addAndMakeVisible(b);
}

DuckworthEditor::DuckworthEditor(DuckworthProcessor& p)
    : AudioProcessorEditor(&p), proc(p), keyboard(p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel(&lnf);
    const Colour oc[3] = { cCyan, cViolet, cGreen };
    for (int i = 0; i < 3; ++i)
    {
        const String n(i + 1);
        oscLevel[i].init(*this, "LEVEL", cOrange); oscLevel[i].attach(par("osc" + n + "level"));
        mixOsc[i].init(*this, "OSC " + n, cPink);  mixOsc[i].attach(par("osc" + n + "level"));
        auto* cp = dynamic_cast<AudioParameterChoice*>(par("osc" + n + "wave"));
        oscWave[i].addItemList(cp->choices, 1);
        addAndMakeVisible(oscWave[i]);
        oscWaveAtt[i] = std::make_unique<ComboBoxParameterAttachment>(*cp, oscWave[i]);
        oscScope[i].fn = [this, i, c = oc[i]](Graphics& g, Rectangle<float> b) { drawWave(g, b, i, c); };
        addAndMakeVisible(oscScope[i]);
    }
    noiseK.init(*this, "NOISE", cPink); noiseK.attach(par("noise"));
    subK.init(*this, "SUB", cPink); subK.attach(par("sub"));
    ringK.init(*this, "RING MOD", cPink); ringK.attach(par("ring"));
    cutoffK.init(*this, "CUTOFF", cYellow); cutoffK.attach(par("cutoff"));
    resoK.init(*this, "RESO", cYellow); resoK.attach(par("reso"));
    cutoffK.s.textFromValueFunction = [](double v) { return String(v, 0) + " Hz"; };

    const char* ek[5] = { "ATTACK", "HOLD", "DECAY", "SUSTAIN", "RELEASE" };
    for (int i = 0; i < 5; ++i) env[i].init(*this, ek[i], cOrange);
    envAmt.init(*this, "AMT", cOrange);
    const char* lk[4] = { "RATE", "DELAY", "SMOOTH", "PHASE" };
    for (int i = 0; i < 4; ++i) lfoK[i].init(*this, lk[i], cPurple);
    const char* fk[4] = { "CHORUS", "DELAY", "REVERB", "DISTORT" };
    const char* fid[4] = { "chorus", "delay", "reverb", "distort" };
    for (int i = 0; i < 4; ++i) { fxK[i].init(*this, fk[i], cLime); fxK[i].attach(par(fid[i])); }
    modAmtK.init(*this, "AMOUNT", cTeal); modAmtK.attach(par("modamt"));
    volumeK.init(*this, "VOLUME", cYellow); volumeK.attach(par("volume"));
    volumeK.s.textFromValueFunction = [](double v) { return String(v, 1) + " dB"; };

    fxMix.setSliderStyle(Slider::LinearHorizontal);
    fxMix.setTextBoxStyle(Slider::NoTextBox, true, 0, 0);
    addAndMakeVisible(fxMix);
    fxMixAtt = std::make_unique<SliderParameterAttachment>(*par("fxmix"), fxMix);

    for (auto* cb : { &modSrc, &modTgt })
    {
        auto* cp = dynamic_cast<AudioParameterChoice*>(par(cb == &modSrc ? "modsrc" : "modtgt"));
        cb->addItemList(cp->choices, 1);
        addAndMakeVisible(*cb);
    }
    modSrcAtt = std::make_unique<ComboBoxParameterAttachment>(*par("modsrc"), modSrc);
    modTgtAtt = std::make_unique<ComboBoxParameterAttachment>(*par("modtgt"), modTgt);

    addTab(tabMain, "MAIN", 10); tabMain.setToggleState(true, dontSendNotification);
    addTab(tabFx, "FX", 10); addTab(tabMatrix, "MATRIX", 10); addTab(tabArp, "ARP", 10);
    for (auto* b : { &tabFx, &tabMatrix, &tabArp }) { b->setEnabled(false); b->setTooltip("Not implemented yet"); }

    const char* et[3] = { "AMP", "FILTER", "PITCH" };
    for (int i = 0; i < 3; ++i)
    {
        addTab(envTabB[i], et[i], 20); addTab(lfoTabB[i], "LFO " + String(i + 1), 21);
        envTabB[i].onClick = [this, i] { envTab = i; retargetEnv(); };
        lfoTabB[i].onClick = [this, i] { lfoTab = i; retargetLfo(); };
    }
    envTabB[0].setToggleState(true, dontSendNotification);
    lfoTabB[0].setToggleState(true, dontSendNotification);
    retargetEnv(); retargetLfo();

    for (int i = 0; i < 3; ++i)
    {
        ftB[i].setButtonText(i == 0 ? "LP" : (i == 1 ? "BP" : "HP"));
        addAndMakeVisible(ftB[i]);
        ftB[i].onClick = [this, i] { ftAtt->setValueAsCompleteGesture((float)i); };
    }
    ftAtt = std::make_unique<ParameterAttachment>(*par("ftype"), [this](float v)
        { for (int i = 0; i < 3; ++i) ftB[i].setToggleState((int)v == i, dontSendNotification); });
    ftAtt->sendInitialUpdate();

    polyB.setButtonText("POLY"); monoB.setButtonText("MONO");
    addAndMakeVisible(polyB); addAndMakeVisible(monoB);
    polyB.onClick = [this] { polyAtt->setValueAsCompleteGesture(0.f); };
    monoB.onClick = [this] { polyAtt->setValueAsCompleteGesture(1.f); };
    polyAtt = std::make_unique<ParameterAttachment>(*par("polymode"), [this](float v)
        { polyB.setToggleState(v < 0.5f, dontSendNotification); monoB.setToggleState(v >= 0.5f, dontSendNotification); });
    polyAtt->sendInitialUpdate();

    envView.fn = [this](Graphics& g, Rectangle<float> b) { drawEnv(g, b); };
    lfoView.fn = [this](Graphics& g, Rectangle<float> b) { drawLfo(g, b); };
    filterView.fn = [this](Graphics& g, Rectangle<float> b) { drawFilter(g, b); };
    meterView.fn = [this](Graphics& g, Rectangle<float> b) { drawMeter(g, b); };
    for (auto* d : { &envView, &lfoView, &filterView, &meterView }) addAndMakeVisible(*d);

    prevB.setButtonText("<"); nextB.setButtonText(">"); saveB.setButtonText("Save"); menuB.setButtonText("Menu"); infoB.setButtonText("?");
    for (auto* b : { &prevB, &nextB, &saveB, &menuB, &infoB }) addAndMakeVisible(*b);
    presetL.setFont(F(24.f)); presetL.setColour(Label::textColourId, cCyan); presetL.setJustificationType(Justification::centred);
    descL.setFont(F(15.f, Font::plain)); descL.setColour(Label::textColourId, Colour(0xff7fb8ff)); descL.setJustificationType(Justification::centred);
    addAndMakeVisible(presetL); addAndMakeVisible(descL);
    showPreset();
    prevB.onClick = [this] { proc.applyPreset(proc.currentPreset - 1); showPreset(); };
    nextB.onClick = [this] { proc.applyPreset(proc.currentPreset + 1); showPreset(); };
    saveB.onClick = [this]
    {
        chooser = std::make_unique<FileChooser>("Save preset", File(), "*.duckpreset");
        chooser->launchAsync(FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
            [this](const FileChooser& fc)
            {
                auto f = fc.getResult();
                if (f != File()) { proc.savePresetFile(f.withFileExtension("duckpreset")); proc.presetName = f.getFileNameWithoutExtension(); proc.presetDesc = "User preset"; showPreset(); }
            });
    };
    menuB.onClick = [this]
    {
        PopupMenu m;
        for (int i = 0; i < 3; ++i) m.addItem(i + 1, "Load wavetable (.wav) into OSC " + String(i + 1) + "...");
        m.addSeparator();
        m.addItem(10, "Load preset file...");
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(&menuB), [this](int r)
        {
            if (r >= 1 && r <= 3)
            {
                chooser = std::make_unique<FileChooser>("Load wavetable", File(), "*.wav");
                chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this, r](const FileChooser& fc)
                {
                    auto f = fc.getResult();
                    if (f.existsAsFile() && !proc.loadWavetable(r - 1, f))
                        AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon, "Wavetable", "Could not read that file.");
                });
            }
            else if (r == 10)
            {
                chooser = std::make_unique<FileChooser>("Load preset", File(), "*.duckpreset");
                chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this](const FileChooser& fc)
                { auto f = fc.getResult(); if (f.existsAsFile() && proc.loadPresetFile(f)) showPreset(); });
            }
        });
    };
    infoB.onClick = [] { AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon, "Duckworth Quack Synth", "Quack Your Sound!\nv0.1.0 - 3 oscillators, ZDF filter, 16 voices."); };

    keyboard.setAvailableRange(36, 84);
    keyboard.setLowestVisibleKey(36);
    keyboard.setScrollButtonsVisible(false);
    addAndMakeVisible(keyboard);

    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio(1536.0 / 1024.0);
    setResizeLimits(768, 512, 2304, 1536);
    setSize(1152, 768);
#if DUCK_OPENGL
    gl.attachTo(*this);
#endif
    startTimerHz(30);
}

DuckworthEditor::~DuckworthEditor()
{
    stopTimer();
#if DUCK_OPENGL
    gl.detach();
#endif
    setLookAndFeel(nullptr);
}

void DuckworthEditor::showPreset()
{
    presetL.setText(proc.presetName.isEmpty() ? "Custom" : proc.presetName, dontSendNotification);
    descL.setText(proc.presetDesc, dontSendNotification);
}

void DuckworthEditor::retargetEnv()
{
    static const char* pre[3] = { "amp", "flt", "pit" };
    static const char* k[5] = { "A", "H", "D", "S", "R" };
    for (int i = 0; i < 5; ++i)
    {
        env[i].att.reset();
        env[i].att = std::make_unique<SliderParameterAttachment>(*par(String(pre[envTab]) + k[i]), env[i].s);
        if (i != 3) env[i].s.textFromValueFunction = [](double v) { return String(v, 3) + " s"; };
        else env[i].s.textFromValueFunction = [](double v) { return String(v * 100.0, 0) + " %"; };
    }
    envAmt.att.reset();
    envAmt.s.setVisible(envTab > 0); envAmt.l.setVisible(envTab > 0);
    if (envTab > 0) envAmt.attach(par(envTab == 1 ? "fenvamt" : "penvamt"));
    envView.repaint();
}

void DuckworthEditor::retargetLfo()
{
    static const char* k[4] = { "rate", "delay", "smooth", "phase" };
    const String n(lfoTab + 1);
    for (int i = 0; i < 4; ++i) lfoK[i].attach(par("lfo" + n + k[i]));
    lfoK[0].s.textFromValueFunction = [](double v) { return String(v, 2) + " Hz"; };
    lfoK[1].s.textFromValueFunction = [](double v) { return String(v, 0) + " ms"; };
    lfoK[2].s.textFromValueFunction = [](double v) { return String(v * 100.0, 0) + " %"; };
    lfoK[3].s.textFromValueFunction = [](double v) { return String(v, 0) + juce::String::fromUTF8(" \xC2\xB0"); };
    lfoView.repaint();
}

void DuckworthEditor::timerCallback()
{
    const float pk = proc.meter.exchange(0.f);
    const float db = Decibels::gainToDecibels(pk, -60.f);
    const float t = jmap(jlimit(-60.f, 0.f, db), -60.f, 0.f, 0.f, 1.f);
    meterSmooth = t > meterSmooth ? t : meterSmooth * 0.88f;
    for (auto& s : oscScope) s.repaint();
    envView.repaint(); lfoView.repaint(); filterView.repaint(); meterView.repaint();
}

void DuckworthEditor::drawWave(Graphics& g, Rectangle<float> b, int osc, Colour c)
{
    g.setColour(Colour(0xff0c0a12)); g.fillRoundedRectangle(b, 6.f);
    g.setColour(Colour(0x14ffffff));
    for (int i = 1; i < 4; ++i) g.drawHorizontalLine((int)(b.getY() + b.getHeight() * i / 4), b.getX(), b.getRight());
    auto t = proc.displayTable(osc);
    if (t == nullptr) return;
    const float frame = rv("osc" + String(osc + 1) + "pos") * (float)(t->numFrames - 1);
    Path p;
    const int pts = (int)b.getWidth();
    for (int i = 0; i <= pts; ++i)
    {
        const float ph = jmin(0.9999f, (float)i / (float)pts);
        const float v = t->read(frame, ph, 2);
        const float x = b.getX() + b.getWidth() * (float)i / (float)pts;
        const float y = b.getCentreY() - v * b.getHeight() * 0.4f;
        if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
    }
    g.setColour(c.withAlpha(0.3f)); g.strokePath(p, PathStrokeType(4.f));
    g.setColour(c); g.strokePath(p, PathStrokeType(1.8f));
}

void DuckworthEditor::drawEnv(Graphics& g, Rectangle<float> b)
{
    g.setColour(Colour(0xff1a0f08)); g.fillRoundedRectangle(b, 6.f);
    static const char* pre[3] = { "amp", "flt", "pit" };
    const String p(pre[envTab]);
    const float A = rv(p + "A"), H = rv(p + "H"), D = rv(p + "D"), S = rv(p + "S"), Rl = rv(p + "R");
    auto w = [](float t) { return std::pow(t, 0.4f); };
    const float wa = w(A), wh = w(H), wd = w(D), ws = 0.6f, wr = w(Rl);
    const float tot = wa + wh + wd + ws + wr;
    auto X = [&](float acc) { return b.getX() + 10.f + (b.getWidth() - 20.f) * acc / tot; };
    auto Y = [&](float l) { return b.getBottom() - 10.f - (b.getHeight() - 20.f) * l; };
    Path path; path.startNewSubPath(X(0), Y(0));
    path.lineTo(X(wa), Y(1)); path.lineTo(X(wa + wh), Y(1));
    for (int i = 1; i <= 24; ++i) { const float t = i / 24.f; path.lineTo(X(wa + wh + wd * t), Y(S + (1.f - S) * std::exp(-4.6f * t))); }
    path.lineTo(X(wa + wh + wd + ws), Y(S));
    for (int i = 1; i <= 24; ++i) { const float t = i / 24.f; path.lineTo(X(wa + wh + wd + ws + wr * t), Y(S * std::exp(-4.6f * t))); }
    g.setColour(cOrange.withAlpha(0.3f)); g.strokePath(path, PathStrokeType(5.f));
    g.setColour(cOrange); g.strokePath(path, PathStrokeType(2.f));
    const float px[4] = { wa, wa + wh, wa + wh + wd, wa + wh + wd + ws };
    const float py[4] = { 1.f, 1.f, S, S };
    g.setColour(cYellow);
    for (int i = 0; i < 4; ++i) g.fillEllipse(X(px[i]) - 4.f, Y(py[i]) - 4.f, 8.f, 8.f);
}

void DuckworthEditor::drawLfo(Graphics& g, Rectangle<float> b)
{
    g.setColour(Colour(0xff120a1c)); g.fillRoundedRectangle(b, 6.f);
    const String n(lfoTab + 1);
    const int shape = (int)rv("lfo" + n + "shape");
    const float phase = rv("lfo" + n + "phase") / 360.f;
    Path p; const int pts = (int)b.getWidth();
    for (int i = 0; i <= pts; ++i)
    {
        double q = (double)i / pts * 2.0 + phase; const double cyc = std::floor(q); q -= cyc;
        const float sh = std::sin((float)cyc * 12.9898f) * 0.9f;
        const float v = lfoShape(shape, q, sh);
        const float x = b.getX() + b.getWidth() * (float)i / (float)pts;
        const float y = b.getCentreY() - v * b.getHeight() * 0.38f;
        if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
    }
    g.setColour(cViolet.withAlpha(0.3f)); g.strokePath(p, PathStrokeType(5.f));
    g.setColour(Colour(0xffe08bff)); g.strokePath(p, PathStrokeType(2.f));
}

void DuckworthEditor::drawFilter(Graphics& g, Rectangle<float> b)
{
    g.setColour(Colour(0xff08181e)); g.fillRoundedRectangle(b, 6.f);
    const float fsr = (float)jmax(proc.getSampleRate(), 44100.0);
    const float fc = jlimit(20.f, fsr * 0.49f, rv("cutoff")), res = rv("reso");
    const int type = (int)rv("ftype");
    const float R2 = 2.f * (1.f - 0.95f * res), pi = MathConstants<float>::pi;
    const float gc = std::tan(pi * fc / fsr);
    Path p; const int pts = (int)b.getWidth();
    for (int i = 0; i <= pts; ++i)
    {
        const float f = 20.f * std::pow(1000.f, (float)i / (float)pts);
        const float W = std::tan(pi * jmin(f, fsr * 0.49f) / fsr) / gc;
        const float re = 1.f - W * W, im = R2 * W, den = std::sqrt(re * re + im * im) + 1e-9f;
        const float mag = type == 0 ? 1.f / den : (type == 1 ? R2 * W / den : W * W / den);
        const float db = Decibels::gainToDecibels(mag, -60.f);
        const float y = jlimit(b.getY() + 2.f, b.getBottom() - 2.f, jmap(db, -48.f, 18.f, b.getBottom(), b.getY()));
        const float x = b.getX() + (float)i;
        if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
    }
    g.setColour(cCyan.withAlpha(0.3f)); g.strokePath(p, PathStrokeType(5.f));
    g.setColour(cCyan); g.strokePath(p, PathStrokeType(2.f));
}

void DuckworthEditor::drawMeter(Graphics& g, Rectangle<float> b)
{
    g.setColour(Colour(0xff0a0a0e)); g.fillRoundedRectangle(b, 5.f);
    const int segs = 20;
    const float h = (b.getHeight() - 8.f) / segs;
    for (int i = 0; i < segs; ++i)
    {
        const bool on = meterSmooth > (float)(i + 1) / segs;
        const Colour c = i < 12 ? cGreen : (i < 17 ? cYellow : Colour(0xffff3b30));
        g.setColour(on ? c : c.withAlpha(0.12f));
        g.fillRoundedRectangle(b.getX() + 5.f, b.getBottom() - 4.f - (float)(i + 1) * h + 1.f, b.getWidth() - 10.f, h - 2.f, 2.f);
    }
}

void DuckworthEditor::paint(Graphics& g)
{
    const float s = sc();
    g.setGradientFill(ColourGradient(Colour(0xff2a1740), 0.f, 0.f, Colour(0xff0b0912), (float)getWidth(), (float)getHeight(), false));
    g.fillAll();
    auto img = [&](const void* d, size_t n, Rect r)
    { auto im = ImageCache::getFromMemory(d, (int)n); if (im.isValid()) g.drawImage(im, R(r).toFloat(), RectanglePlacement::stretchToFit);
      else { g.setColour(cYellow); g.setFont(F(40.f * s)); g.drawText("Duckworth Quack Synth", R(r), Justification::centred); } };
    img(BinaryData::header_png, (size_t)BinaryData::header_pngSize, Rect(0, 0, 665, 205));
    img(BinaryData::mascot_png, (size_t)BinaryData::mascot_pngSize, Rect(548, 80, 417, 485));

    auto panel = [&](Rect r, Colour c, const String& title)
    {
        auto b = R(r).toFloat();
        g.setGradientFill(ColourGradient(c.withMultipliedBrightness(0.4f), b.getX(), b.getY(), Colour(0xff17121f), b.getX(), b.getBottom(), false));
        g.fillRoundedRectangle(b, 14.f * s);
        g.setColour(c); g.drawRoundedRectangle(b.reduced(1.5f * s), 14.f * s, 3.f * s);
        if (title.isNotEmpty())
        {
            g.setColour(c.brighter(0.3f)); g.setFont(F(26.f * s));
            g.drawText(title, R(r.getX() + 24, r.getY() + 8, 300, 36), Justification::left);
        }
    };
    panel(Rect(10, 205, 535, 352), cOrange, "OSCILLATORS");
    panel(Rect(968, 205, 300, 352), cPink, "MIXER");
    panel(Rect(1275, 205, 255, 352), cTeal, "FILTER");
    panel(Rect(10, 570, 515, 298), cOrange, "ENVELOPES");
    panel(Rect(535, 570, 490, 298), cPurple, "LFOs");
    panel(Rect(1027, 575, 445, 292), cLime, "EFFECTS");
    panel(Rect(10, 878, 340, 140), cTeal, "MODULATION");
    panel(Rect(1152, 880, 150, 138), cTeal, {});
    panel(Rect(1315, 880, 130, 138), cOrange, {});
    panel(Rect(780, 22, 415, 70), Colour(0xff3a3a48), {});

    g.setColour(Colours::white); g.setFont(F(16.f * s));
    g.drawText("SOURCE", R(22, 925, 100, 30), Justification::left);
    g.drawText("TARGET", R(22, 960, 100, 30), Justification::left);
    g.drawText("FX MIX", R(1050, 812, 80, 26), Justification::left);
    g.drawText("POLY / MONO", R(1152, 886, 150, 26), Justification::centred);
    g.saveState();
    g.addTransform(AffineTransform::rotation(-0.2f, 1440.f * s, 130.f * s));
    g.setColour(cYellow); g.setFont(F(34.f * s));
    g.drawText("Quack", R(1330, 70, 200, 50), Justification::centred);
    g.setColour(cCyan);
    g.drawText("Your Sound!", R(1330, 112, 200, 50), Justification::centred);
    g.restoreState();
}

void DuckworthEditor::place(Knob& k, int cx, int cy, int d, int labelY, int labelW)
{
    k.place(R(cx - d / 2, cy - d / 2, d, d), R(cx - labelW / 2, labelY, labelW, 24));
}

void DuckworthEditor::resized()
{
    const int ox[3] = { 40, 210, 380 };
    for (int i = 0; i < 3; ++i)
    {
        oscWave[i].setBounds(R(ox[i], 265, 140, 30));
        oscScope[i].setBounds(R(ox[i], 315, 140, 105));
        place(oscLevel[i], ox[i] + 70, 470, 84, 512, 80);
    }
    const int mx[3] = { 1028, 1119, 1210 };
    for (int i = 0; i < 3; ++i) place(mixOsc[i], mx[i], 340, 84, 383, 80);
    place(noiseK, mx[0], 470, 76, 505, 80); place(subK, mx[1], 470, 76, 505, 80); place(ringK, mx[2], 470, 76, 505, 84);
    filterView.setBounds(R(1292, 262, 215, 122));
    place(cutoffK, 1353, 450, 112, 497, 90); place(resoK, 1462, 457, 66, 490, 70);
    const int bx[3] = { 1322, 1385, 1448 };
    for (int i = 0; i < 3; ++i) ftB[i].setBounds(R(bx[i], 527, 58, 28));

    const int ex[3] = { 72, 207, 352 };
    for (int i = 0; i < 3; ++i) envTabB[i].setBounds(R(ex[i], 615, 110, 32));
    envView.setBounds(R(35, 655, 465, 108));
    const int ecx[5] = { 76, 170, 267, 362, 459 };
    for (int i = 0; i < 5; ++i) place(env[i], ecx[i], 797, 58, 828, 90);
    envAmt.place(R(465, 575, 44, 44), R(412, 585, 52, 22));

    const int lx[3] = { 606, 731, 856 };
    for (int i = 0; i < 3; ++i) lfoTabB[i].setBounds(R(lx[i], 615, 110, 32));
    lfoView.setBounds(R(550, 655, 445, 108));
    const int lcx[4] = { 617, 722, 830, 937 };
    for (int i = 0; i < 4; ++i) place(lfoK[i], lcx[i], 795, 56, 828, 100);

    const int fcx[4] = { 1088, 1192, 1297, 1404 };
    for (int i = 0; i < 4; ++i) place(fxK[i], fcx[i], 695, 82, 740, 100);
    fxMix.setBounds(R(1130, 805, 308, 40));
    meterView.setBounds(R(1478, 580, 52, 258));

    modSrc.setBounds(R(125, 925, 130, 30)); modTgt.setBounds(R(125, 960, 130, 30));
    place(modAmtK, 300, 945, 56, 975, 80);
    keyboard.setBounds(R(358, 880, 782, 138));
    keyboard.setKeyWidth(keyboard.getWidth() / 29.f);
    polyB.setBounds(R(1168, 922, 118, 32)); monoB.setBounds(R(1168, 962, 118, 32));
    place(volumeK, 1380, 960, 88, 0, 100);
    volumeK.l.setBounds(R(1320, 884, 120, 24));

    tabMain.setBounds(R(860, 118, 108, 48)); tabFx.setBounds(R(975, 118, 108, 48));
    tabMatrix.setBounds(R(1090, 118, 108, 48)); tabArp.setBounds(R(1205, 118, 108, 48));
    prevB.setBounds(R(795, 36, 34, 34)); nextB.setBounds(R(1150, 36, 34, 34));
    presetL.setBounds(R(835, 26, 310, 32)); descL.setBounds(R(835, 58, 310, 24));
    saveB.setBounds(R(1215, 28, 60, 40)); menuB.setBounds(R(1282, 28, 60, 40)); infoB.setBounds(R(1349, 28, 40, 40));
}
