#include "PluginEditor.h"

static const juce::Colour kChColour[NUM_CHANNELS] = {
    juce::Colour(0xff00ff88),   // mint   — Volume
    juce::Colour(0xffff6666),   // coral  — Duty
    juce::Colour(0xff9980ff),   // lavender — Pitch
    juce::Colour(0xffffbf33),   // amber  — Fine
};

static void styleKnob (juce::Slider& s, juce::Label& l, const char* text)
{
    s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 46, 14);
    l.setText (text, juce::dontSendNotification);
    l.setFont (9.0f);
    l.setJustificationType (juce::Justification::centred);
    l.setColour (juce::Label::textColourId, juce::Colours::white);
}

SneezeAudioProcessorEditor::SneezeAudioProcessorEditor (SneezeAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor       (p),
      rendererV            (p.apvts, 0),
      rendererD            (p.apvts, 1),
      rendererP            (p.apvts, 2),
      rendererF            (p.apvts, 3),
      volumeAttachment     (p.apvts, "masterVolume", volumeSlider),
      nesFilterAttachment  (p.apvts, "nesFilter",    nesFilterButton),
      legatoAttachment     (p.apvts, "legato",       legatoButton),
      portaAttachment      (p.apvts, "portamento",   portaButton),
      legatoTimeAttachment (p.apvts, "legatoTime",   legatoTimeKnob),
      portaSpeedAttachment (p.apvts, "portaSpeed",   portaSpeedKnob),
      attackAttachment     (p.apvts, "attack",        attackKnob),
      decayAttachment      (p.apvts, "decay",         decayKnob),
      sustainAttachment    (p.apvts, "sustain",       sustainKnob),
      releaseAttachment    (p.apvts, "release",       releaseKnob)
{
    rnd[0] = &rendererV;
    rnd[1] = &rendererD;
    rnd[2] = &rendererP;
    rnd[3] = &rendererF;

    // Per-channel LFO controls
    for (int c = 0; c < NUM_CHANNELS; ++c)
    {
        juce::String px = kChPrefix[c];

        styleKnob (ch[c].stepsKnob, ch[c].stepsLabel, "Steps");
        styleKnob (ch[c].loopKnob,  ch[c].loopLabel,  "Loop");
        styleKnob (ch[c].timeKnob,  ch[c].timeLabel,  "Time");

        ch[c].chLabel.setText (kChName[c], juce::dontSendNotification);
        ch[c].chLabel.setFont (juce::Font("Courier New", 11.0f, juce::Font::bold));
        ch[c].chLabel.setColour (juce::Label::textColourId, kChColour[c]);
        ch[c].chLabel.setJustificationType (juce::Justification::centredLeft);

        ch[c].syncButton.setButtonText ("Sync");
        ch[c].syncButton.setColour (juce::ToggleButton::tickColourId,        kChColour[c]);
        ch[c].syncButton.setColour (juce::ToggleButton::textColourId,        juce::Colours::white);
        ch[c].syncButton.setColour (juce::ToggleButton::tickDisabledColourId, juce::Colours::grey);

        ch[c].stepsAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
            (p.apvts, px + "lfoSteps",  ch[c].stepsKnob);
        ch[c].loopAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
            (p.apvts, px + "loopPoint", ch[c].loopKnob);
        ch[c].timeAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
            (p.apvts, px + "stepTime",  ch[c].timeKnob);
        ch[c].syncAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>
            (p.apvts, px + "tempoSync", ch[c].syncButton);

        addAndMakeVisible (ch[c].stepsKnob);
        addAndMakeVisible (ch[c].loopKnob);
        addAndMakeVisible (ch[c].timeKnob);
        addAndMakeVisible (ch[c].stepsLabel);
        addAndMakeVisible (ch[c].loopLabel);
        addAndMakeVisible (ch[c].timeLabel);
        addAndMakeVisible (ch[c].chLabel);
        addAndMakeVisible (ch[c].syncButton);
    }

    //   Master controls
    volumeSlider.setSliderStyle (juce::Slider::LinearVertical);
    volumeSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 55, 16);



    auto accent = juce::Colour(0xff00ff88);
    for (auto* btn : { &nesFilterButton, &legatoButton, &portaButton })
    {
        btn->setColour (juce::ToggleButton::textColourId,        juce::Colours::white);
        btn->setColour (juce::ToggleButton::tickColourId,        accent);
        btn->setColour (juce::ToggleButton::tickDisabledColourId, juce::Colours::grey);
    }

    styleKnob (legatoTimeKnob, legatoTimeLabel, "Legato ms");
    styleKnob (portaSpeedKnob, portaSpeedLabel, "Porta ms");
    styleKnob (attackKnob,     attackLabel,     "Attack");
    styleKnob (decayKnob,      decayLabel,      "Decay");
    styleKnob (sustainKnob,    sustainLabel,    "Sustain");
    styleKnob (releaseKnob,    releaseLabel,    "Release");

    addAndMakeVisible (attackKnob);
    addAndMakeVisible (decayKnob);
    addAndMakeVisible (sustainKnob);
    addAndMakeVisible (releaseKnob);
    addAndMakeVisible (attackLabel);
    addAndMakeVisible (decayLabel);
    addAndMakeVisible (sustainLabel);
    addAndMakeVisible (releaseLabel);

    addAndMakeVisible (volumeSlider);
    addAndMakeVisible (nesFilterButton);
    addAndMakeVisible (legatoButton);
    addAndMakeVisible (legatoTimeKnob);
    addAndMakeVisible (legatoTimeLabel);
    addAndMakeVisible (portaButton);
    addAndMakeVisible (portaSpeedKnob);
    addAndMakeVisible (portaSpeedLabel);
    addAndMakeVisible(randomizeButton);
    addAndMakeVisible(resetButton);

    // Wave selector ComboBox
    waveSelector.addItem ("Pulse",    1);
    waveSelector.addItem ("Triangle", 2);
    waveSelector.addItem ("Noise",    3);
    waveSelector.addItem ("Sine",     4);
    waveSelector.setSelectedId (1, juce::dontSendNotification);
    waveSelector.setColour (juce::ComboBox::backgroundColourId, juce::Colour(0xff1a1a2e));
    waveSelector.setColour (juce::ComboBox::textColourId,       juce::Colour(0xff00ff88));
    waveSelector.setColour (juce::ComboBox::outlineColourId,    juce::Colour(0xff00ff88));
    waveSelector.onChange = [this]
    {
        int type = waveSelector.getSelectedId() - 1; // 0-based
        if (auto* p = audioProcessor.apvts.getParameter("waveType"))
            p->setValueNotifyingHost(p->convertTo0to1((float)type));
    };
    addAndMakeVisible (waveSelector);

    voiceModeSelector.addItem ("Mono", 1);
    voiceModeSelector.addItem ("Poly", 2);
    voiceModeSelector.setSelectedId (1, juce::dontSendNotification);
    voiceModeSelector.setColour (juce::ComboBox::backgroundColourId, juce::Colour(0xff1a1a2e));
    voiceModeSelector.setColour (juce::ComboBox::textColourId,       juce::Colour(0xff00ff88));
    voiceModeSelector.setColour (juce::ComboBox::outlineColourId,    juce::Colour(0xff00ff88));
    voiceModeSelector.onChange = [this]
    {
        int mode = voiceModeSelector.getSelectedId() - 1;
        if (auto* p = audioProcessor.apvts.getParameter("voiceMode"))
            p->setValueNotifyingHost(p->convertTo0to1((float)mode));
    };
    addAndMakeVisible (voiceModeSelector);

    randomizeButton.setColour (juce::TextButton::buttonColourId,  juce::Colour(0xff003322));
    randomizeButton.setColour (juce::TextButton::textColourOffId, juce::Colour(0xff00ff88));
    randomizeButton.onClick =
        [this] {
          auto &apvts = audioProcessor.apvts;
          juce::Random rng;
          for (int c = 0; c < NUM_CHANNELS; ++c) {
            int numSteps = (int)apvts.getRawParameterValue(juce::String(kChPrefix[c]) + "lfoSteps")->load();
            for (int s = 0; s < numSteps; ++s)
              if (auto *prm = apvts.getParameter(juce::String(kChPrefix[c]) +
                                                 "step" + juce::String(s)))
                prm->setValueNotifyingHost(rng.nextFloat());
          }
        };

    resetButton.setColour(juce::TextButton::buttonColourId,
                          juce::Colour(0xff1a1a2e));
    resetButton.setColour(juce::TextButton::textColourOffId,
                          juce::Colour(0xff00ff88));

    //reset values to default variables
    resetButton.onClick = [this] {
      auto &apvts = audioProcessor.apvts;
      for (int channel = 0; channel < NUM_CHANNELS; ++channel) {
        juce::String prefix = juce::String(kChPrefix[channel]);
        float defaultStepValue = (channel == 2 || channel == 3) ? 0.5f : 1.0f;
        for(int stepIndex = 0; stepIndex < SneezeAudioProcessor::maxLFOSteps; ++stepIndex){
        if (auto *param =
                apvts.getParameter(prefix + "step" + juce::String(stepIndex)))
          param->setValueNotifyingHost(defaultStepValue);
        }
        if (auto *param = apvts.getParameter(prefix + "lfoSteps"))
          param->setValueNotifyingHost(param->convertTo0to1(4.0f));
        if (auto *param = apvts.getParameter(prefix + "loopPoint"))
          param->setValueNotifyingHost(param->convertTo0to1(0.0f));
        if (auto *param = apvts.getParameter(prefix + "stepTime"))
          param->setValueNotifyingHost(param->convertTo0to1(100.0f));
        if (auto *param = apvts.getParameter(prefix + "tempoSync"))
          param->setValueNotifyingHost(0.0f);
      }
    };


    int editorH = 2 * (COL_HDR_H + PANEL_H + CTRL_H) + ROW_GAP + ADSR_H + MASTER_H + TITLE_H;
    setSize (1000, editorH);
    startTimerHz (20);
}

SneezeAudioProcessorEditor::~SneezeAudioProcessorEditor()
{
    stopTimer();
    for (int c = 0; c < NUM_CHANNELS; ++c)
        rnd[c]->shutdown();
}

void SneezeAudioProcessorEditor::parentHierarchyChanged()
{
    if (getPeer())
        resized();
}

void SneezeAudioProcessorEditor::timerCallback()
{
    // Repaint column header strips for all panels
    for (int c = 0; c < NUM_CHANNELS; ++c)
        if (rnd[c]->isReady())
            repaint (panelRect(c).withHeight(COL_HDR_H));
}

// Layout helper
juce::Rectangle<int> SneezeAudioProcessorEditor::panelRect (int c) const
{
    int w       = getWidth();
    int halfW   = (w - PANEL_GAP) / 2;
    int cellH   = COL_HDR_H + PANEL_H;
    int row     = (c == 2 || c == 3) ? 1 : 0;
    int col     = (c == 1 || c == 3) ? 1 : 0;

    int x = col == 0 ? 0 : halfW + PANEL_GAP;
    int y = row * (cellH + CTRL_H + ROW_GAP);
    return { x, y, halfW, cellH };
}

void SneezeAudioProcessorEditor::paint(juce::Graphics &g) {
  const auto borderColor = juce::Colour(0xff333344);
  const auto strokeWidth = 5.0f;
    // Background
    g.fillAll (juce::Colour(0xff0e0e12));

    //  Master strip background
    int gridH = gridAreaHeight() + 2 * CTRL_H;
    auto masterArea = getLocalBounds().withTrimmedTop(gridH);
    g.setColour(juce::Colour(0xff111111));
    g.fillRect(masterArea);

    auto adsrBounds = getLocalBounds().withTrimmedTop(gridH).withHeight(ADSR_H);
    g.setColour(borderColor);
    g.drawRect(adsrBounds, strokeWidth + 1);

    g.setColour(borderColor);
    g.drawRect(masterArea, (int)strokeWidth);

    g.setColour (juce::Colour(0xff00ff88));
    g.setFont(juce::Font("Courier New", 20.0f, juce::Font::bold));

    auto titleArea = masterArea.removeFromTop(TITLE_H).withTrimmedTop((int)strokeWidth);
    g.drawText("SNEEZE", titleArea, juce::Justification::centred);

    // Per-panel column headers
    for (int c = 0; c < NUM_CHANNELS; ++c)
    {
        auto pr   = panelRect(c);
        auto hdr  = pr.withHeight(COL_HDR_H);
        auto vsr = pr.withTrimmedTop(COL_HDR_H);
        auto ctr = juce::Rectangle<int>(pr.getX(), pr.getBottom(),
                                        pr.getWidth(), CTRL_H);

        g.setColour(juce::Colour(0xff111111));
        g.fillRect(ctr);
        g.setColour(juce::Colour(0xff333344));
        g.drawRect(ctr, 5);

        g.setColour (juce::Colour(0xff0e0e12));
        g.fillRect (hdr);
        g.setColour (juce::Colour(0xff333344));
        g.drawLine ((float)hdr.getX(), (float)hdr.getBottom(),
                    (float)hdr.getRight(), (float)hdr.getBottom(), 1.0f);

        // Channel name in header
        g.setColour (kChColour[c]);
        g.setFont (juce::Font("Courier New", 11.0f, juce::Font::bold));
        g.drawText (kChName[c], hdr.reduced(4, 1), juce::Justification::centredLeft);

        if (!rnd[c]->isReady())
        {
            g.setColour (juce::Colour(0xff222222));
            g.fillRect (vsr);
            g.setColour (juce::Colours::grey);
            g.setFont (11.0f);
            g.drawText ("Initialising...", vsr, juce::Justification::centred);
            continue;
        }

        // Column numbers
        int numSteps = juce::jlimit(1, VulkanRenderer::MAX_STEPS,
            (int)audioProcessor.apvts.getRawParameterValue(
                juce::String(kChPrefix[c]) + "lfoSteps")->load());
        g.setFont (10.0f);
        for (int s = 0; s < numSteps; ++s)
        {
            float sx     = rnd[c]->getColScreenX(s);
            int   labelX = vsr.getX() + (int)sx;
            g.setColour (juce::Colour(0xff888899));
            g.drawText (juce::String(s + 1),
                        juce::Rectangle<int>(labelX - 12, hdr.getY() + 2, 24, COL_HDR_H - 4),
                        juce::Justification::centred);
        }
    }
}

void SneezeAudioProcessorEditor::resized()
{
    auto* peer = getPeer();
    if (peer)
    {
        int peerH = getTopLevelComponent()->getHeight();
        for (int c = 0; c < NUM_CHANNELS; ++c)
        {
            auto vb = rectInPeer(vulkanSubRect(c));
            if (!rnd[c]->isReady() && !rnd[c]->isInitialising())
                rnd[c]->init (peer->getNativeHandle(), peerH, vb);
            else if (rnd[c]->isReady())
                rnd[c]->resize (peer->getNativeHandle(), peerH, vb);
        }
    }

    // Per-channel controls below each panel
    for (int c = 0; c < NUM_CHANNELS; ++c)
    {
        auto pr   = panelRect(c);
        auto ctrl = juce::Rectangle<int>(pr.getX(), pr.getBottom(),
                                         pr.getWidth(), CTRL_H)
                        .reduced(4, 4);
        ctrl.removeFromLeft(12); //shift to right

        ch[c].chLabel.setBounds(ctrl.removeFromTop(14));

        auto syncCol = ctrl.removeFromRight(60);
        ch[c].syncButton.setBounds (syncCol.withSizeKeepingCentre(56, 20).translated(0, 8));

        // 3 knobs share remaining space equally
        int kW = ctrl.getWidth() / 3;

        auto kArea = ctrl.removeFromLeft(kW);
        ch[c].stepsLabel.setBounds (kArea.removeFromBottom(13));
        ch[c].stepsKnob.setBounds  (kArea);

        kArea = ctrl.removeFromLeft(kW);
        ch[c].loopLabel.setBounds (kArea.removeFromBottom(13));
        ch[c].loopKnob.setBounds  (kArea);

        kArea = ctrl;
        ch[c].timeLabel.setBounds (kArea.removeFromBottom(13));
        ch[c].timeKnob.setBounds  (kArea);
    }

    // ADSR row - full width, above master strip
    int gridH    = gridAreaHeight() + 2 * CTRL_H;
    auto adsrRow = getLocalBounds().withTrimmedTop(gridH).withHeight(ADSR_H).reduced(10, 6);
    int  adsrLabelH = 14;
    int  adsrColW   = adsrRow.getWidth() / 4;

    auto atkArea = adsrRow.removeFromLeft(adsrColW);
    attackLabel.setBounds  (atkArea.removeFromBottom(adsrLabelH));
    attackKnob.setBounds   (atkArea);

    auto decArea = adsrRow.removeFromLeft(adsrColW);
    decayLabel.setBounds   (decArea.removeFromBottom(adsrLabelH));
    decayKnob.setBounds    (decArea);

    auto susArea = adsrRow.removeFromLeft(adsrColW);
    sustainLabel.setBounds (susArea.removeFromBottom(adsrLabelH));
    sustainKnob.setBounds  (susArea);

    releaseLabel.setBounds (adsrRow.removeFromBottom(adsrLabelH));
    releaseKnob.setBounds  (adsrRow);

    // Master controls strip — full width
    auto area = getLocalBounds()
                    .withTrimmedTop(gridH + ADSR_H + TITLE_H)
                    .reduced(10, 6)
                    .translated(0, 0); // <-- Adjust -10 (e.g. -8, -12, -16)
                                         // to move everything up

    int labelH = 14;
    int knobH  = area.getHeight() - labelH;

    int W    = area.getWidth();
    int col9 = W / 9;

    // Selector Boxes
    auto selectorCol = area.removeFromLeft(col9).reduced(2, 4);
    int  selectorH   = selectorCol.getHeight() / 2;
    waveSelector     .setBounds (selectorCol.removeFromTop(selectorH).withSizeKeepingCentre(col9 - 8, 24));
    voiceModeSelector.setBounds (selectorCol.withSizeKeepingCentre( col9 - 8, 24));

    // Volume slider
    auto volCol = area.removeFromLeft(col9);
    volumeSlider.setBounds (volCol);

    // NES Filter toggle
    nesFilterButton.setBounds (area.removeFromLeft(col9).withSizeKeepingCentre(col9 - 4, 22));

    // Legato toggle
    legatoButton.setBounds (area.removeFromLeft(col9).withSizeKeepingCentre(col9 - 4, 22));

    // Legato Time knob
    auto ltCol = area.removeFromLeft(col9);
    legatoTimeLabel.setBounds (ltCol.removeFromBottom(labelH));
    legatoTimeKnob.setBounds (ltCol);

    // Portamento toggle
    portaButton.setBounds (area.removeFromLeft(col9).withSizeKeepingCentre(col9 - 4, 22));

    // Porta Speed knob
    auto psCol = area.removeFromLeft(col9);
    portaSpeedLabel.setBounds (psCol.removeFromBottom(labelH));
    portaSpeedKnob.setBounds (psCol);

    // Randomize button
    int buttonHeight = 22;
    int gap = 4;
    int centerY = area.getCentreY();
                                      randomizeButton.setBounds (area.withSizeKeepingCentre(area.getWidth() - 4, buttonHeight).withY(centerY + gap/2));
    resetButton.setBounds(area.withSizeKeepingCentre(area.getWidth() - 4, buttonHeight).withY(centerY - buttonHeight - gap / 2));
}


//Vulkan Helper functions for mouse click and interact.

void SneezeAudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    for (int c = 0; c < NUM_CHANNELS; ++c)
    {
        if (!rnd[c]->isReady()) continue;

        auto pRect  = panelRect(c);
        auto horizontalHeaderRect = pRect.withHeight(COL_HDR_H);
        auto verticalHeaderRect = pRect.withTrimmedTop(COL_HDR_H);

        // Click logic to select column if vertically in line
        if (horizontalHeaderRect.contains(e.getPosition()))
        {
            int numSteps = juce::jlimit(1, VulkanRenderer::MAX_STEPS,
                (int)audioProcessor.apvts.getRawParameterValue(
                    juce::String(kChPrefix[c]) + "lfoSteps")->load());
            int best = 0; float bestD = 1e9f;
            for (int s = 0; s < numSteps; ++s)
            {
                float sx      = rnd[c]->getColScreenX(s);
                float screenX = (float)verticalHeaderRect.getX() + sx;
                float d = std::abs(screenX - (float)e.x);
                if (d < bestD) { bestD = d; best = s; }
            }
            rnd[c]->selectCol(best);
            return;
        }

        // Click in Vulkan sub-window
        if (verticalHeaderRect.contains(e.getPosition()))
        {
            rnd[c]->mouseDown(e.x - verticalHeaderRect.getX(), e.y - verticalHeaderRect.getY());
            return;
        }
    }
}

void SneezeAudioProcessorEditor::mouseDrag (const juce::MouseEvent& e)
{
    for (int c = 0; c < NUM_CHANNELS; ++c)
    {
        if (!rnd[c]->isReady()) continue;
        auto verticalHeaderRect = panelRect(c).withTrimmedTop(COL_HDR_H);
        if (verticalHeaderRect.contains(e.getPosition()))
        {
            rnd[c]->mouseDrag(e.x - verticalHeaderRect.getX(), e.y - verticalHeaderRect.getY());
            return;
        }
        // Also forward drag if this renderer is actively dragging
        rnd[c]->mouseDrag(e.x - verticalHeaderRect.getX(), e.y - verticalHeaderRect.getY());
    }
}

void SneezeAudioProcessorEditor::mouseUp (const juce::MouseEvent&)
{
    for (int c = 0; c < NUM_CHANNELS; ++c)
        rnd[c]->mouseUp();
}
