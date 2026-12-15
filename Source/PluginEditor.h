#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "VulkanRenderer.h"

class SneezeAudioProcessorEditor : public juce::AudioProcessorEditor,
                                   private juce::Timer
{
public:
    // Layout constants
    static constexpr int PANEL_H   = 140;  // height of each Vulkan sub-window
    static constexpr int CTRL_H    = 110;   // height of controls below each sub-window
    static constexpr int PANEL_GAP = 6;    // gap between left and right panels
    static constexpr int COL_HDR_H = 18;   // column number strip above each Vulkan sub-window
    static constexpr int ROW_GAP   = 10;   // gap between top and bottom rows
    static constexpr int MASTER_H  = 110;   // master strip height
    static constexpr int ADSR_H    = 100;   // ADSR row height
    static constexpr int TITLE_H   = 24;   // title strip height

    SneezeAudioProcessorEditor (SneezeAudioProcessor&);
    ~SneezeAudioProcessorEditor() override;

    void paint   (juce::Graphics&) override;
    void resized () override;

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp   (const juce::MouseEvent&) override;

    void parentHierarchyChanged() override;

private:
    void timerCallback() override;

    // This is the full panel area including col-header and Vulkan sub-window.
    juce::Rectangle<int> panelRect (int c) const;

    // Returns just the Vulkan sub-window rect, doesnt include col header
    juce::Rectangle<int> vulkanSubRect (int c) const
    { return panelRect(c).withTrimmedTop(COL_HDR_H); }

    // Converts in editor stuff to vulkan local coords
    juce::Rectangle<int> rectInPeer (juce::Rectangle<int> editorLocal) const
    {
        auto* top    = getTopLevelComponent();
        auto  origin = top->getLocalPoint (this, juce::Point<int>(0, 0));
        return editorLocal.translated (origin.x, origin.y);
    }

    // Total height of the 3D grid area
    int gridAreaHeight() const
    {
        return 2 * (COL_HDR_H + PANEL_H) + ROW_GAP;
    }

    SneezeAudioProcessor& audioProcessor;

    // Four VulkanRenderer instances, one per channel
    VulkanRenderer rendererV;   // ch0 Volume
    VulkanRenderer rendererD;   // ch1 Duty
    VulkanRenderer rendererP;   // ch2 Pitch
    VulkanRenderer rendererF;   // ch3 Fine

    VulkanRenderer* rnd[NUM_CHANNELS];

    // per channel lfo inputs
    // ch0=Volume, ch1=Duty, ch2=Pitch, ch3=Fine
    struct ChControls {
        juce::Slider stepsKnob, loopKnob, timeKnob;
        juce::Label  stepsLabel, loopLabel, timeLabel, chLabel;
        juce::ToggleButton syncButton;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
            stepsAtt, loopAtt, timeAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>
            syncAtt;
    };
    ChControls ch[NUM_CHANNELS];

    // Master controls UI
    juce::Slider volumeSlider;
    juce::AudioProcessorValueTreeState::SliderAttachment volumeAttachment;

    juce::ToggleButton nesFilterButton { "NES Filter" };
    juce::ToggleButton legatoButton    { "Legato"     };
    juce::ToggleButton portaButton     { "Porta"      };
    juce::AudioProcessorValueTreeState::ButtonAttachment nesFilterAttachment,
                                                          legatoAttachment,
                                                          portaAttachment;

    juce::Slider portaSpeedKnob;
    juce::Label  portaSpeedLabel;
    juce::AudioProcessorValueTreeState::SliderAttachment portaSpeedAttachment;

    juce::Slider attackKnob, decayKnob, sustainKnob, releaseKnob;
    juce::Label  attackLabel, decayLabel, sustainLabel, releaseLabel;
    juce::AudioProcessorValueTreeState::SliderAttachment attackAttachment,
                                                          decayAttachment,
                                                          sustainAttachment,
                                                          releaseAttachment;

    juce::ComboBox waveSelector;
    juce::ComboBox voiceModeSelector;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveSelectorAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> voiceModeSelectorAttachment;

    juce::TextButton randomizeButton{"Randomize"};
  juce :: TextButton resetButton{"Reset"};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SneezeAudioProcessorEditor)
};
