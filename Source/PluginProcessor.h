#pragma once

#include <JuceHeader.h>
#include <chowdsp_wdf/chowdsp_wdf.h>
#include "VulkanRenderer.h"  // for MAX_STEPS

class SneezeAudioProcessor : public juce::AudioProcessor
{
public:
    SneezeAudioProcessor();
    ~SneezeAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // 2A03 Duty Cycle values lowkey deprecated but I don't want to delete yet
    static constexpr float dutyValues[4] = { 0.125f, 0.25f, 0.5f, 0.75f };
    static constexpr int   maxLFOSteps   = VulkanRenderer::MAX_STEPS;

  private:
    static constexpr int MAX_VOICES = 8;

    enum class EnvStage { Idle, Attack, Decay, Sustain, Release };

    struct Voice {
      double   phase        = 0.0;
      double   frequency    = 0.0;
      double   targetFreq   = 0.0;
      double   portaFreq    = 0.0;
      bool     noteIsOn     = false;
      int      midiNote     = -1;
      uint16_t noiseLFSR    = 1;
      double   noisePhaseAcc = 0.0;
      EnvStage envStage     = EnvStage::Idle;
      float    envLevel     = 0.0f;
    };
  Voice voices[MAX_VOICES];
    double currentSampleRate = 44100.0;

    int    currentLFOStep[NUM_CHANNELS]       = {};
    double samplesUntilNextStep[NUM_CHANNELS] = {};
    double computeStepSamples (float stepTimeMs, bool tempoSync, double bpm) const;

  //basic chip emulation components
    using ResT = chowdsp::wdft::ResistorT<float>;
    using CapT = chowdsp::wdft::CapacitorT<float>;
    using SerT = chowdsp::wdft::WDFSeriesT<float, ResT, CapT>;
    using VsT = chowdsp::wdft::IdealVoltageSourceT<float, SerT>;

    ResT R1{100.0f};  // 100 ohm output impedance
    CapT C1{1.0e-7f}; // 100 nf - fc = 15.9kHz
    SerT S1;
    VsT Vs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SneezeAudioProcessor)
};
