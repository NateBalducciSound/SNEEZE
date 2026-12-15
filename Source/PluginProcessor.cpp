#include "PluginProcessor.h"
#include "PluginEditor.h"

constexpr float SneezeAudioProcessor::dutyValues[4];

SneezeAudioProcessor::SneezeAudioProcessor()
    : AudioProcessor(
          BusesProperties()
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout()), S1(R1, C1), Vs(S1)
{}

static inline double polyblep(double currentPhase, double phaseIncrement) {
  if (currentPhase < phaseIncrement) {
    currentPhase /= phaseIncrement;
    return currentPhase + currentPhase - currentPhase * currentPhase - 1.0;
  }
  if (currentPhase > 1.0 - phaseIncrement) {
    currentPhase = (currentPhase - 1.0) / phaseIncrement;
    return currentPhase * currentPhase + currentPhase + currentPhase + 1.0;
  }
  return 0.0;
}

//Tri step organic variation matrix
static const float triSteps[32] = {
    -1.000f, -0.900f, -0.780f, -0.650f, -0.520f, -0.390f, -0.260f, -0.130f,
    0.000f,  0.140f,  0.280f,  0.410f,  0.540f,  0.670f,  0.790f,  0.930f,
    0.980f,  0.870f,  0.740f,  0.610f,  0.480f,  0.350f,  0.220f,  0.090f,
    -0.040f, -0.170f, -0.310f, -0.440f, -0.570f, -0.700f, -0.830f, -0.960f};

static float triTable[512] = {};
static bool triTableReady = false;

juce::AudioProcessorValueTreeState::ParameterLayout SneezeAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Master controls
    params.push_back(std::make_unique<juce::AudioParameterFloat>("masterVolume", "Master Volume", 0.0f, 1.0f, 0.7f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("duty", "Duty Cycle",
        juce::NormalisableRange<float>(0.01f, 0.99f), 0.25f));
    params.push_back(std::make_unique<juce::AudioParameterInt> ("waveType",   "Wave Type",  0, 3, 0));
    params.push_back(std::make_unique<juce::AudioParameterBool>("nesFilter",  "NES Filter", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>("legato",     "Legato",     false));
    params.push_back(std::make_unique<juce::AudioParameterBool>("portamento", "Portamento", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("portaSpeed","Porta Speed", 1.0f, 1000.0f, 100.0f));
    params.push_back(std::make_unique<juce::AudioParameterInt> ("voiceMode", "Voice Mode",  1, 2, 1));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("attack",   "Attack",   0.0f, 2000.0f, 10.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("decay",    "Decay",    0.0f, 2000.0f, 100.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("sustain",  "Sustain",  0.0f, 1.0f,    0.8f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("release",  "Release",  0.0f, 2000.0f, 100.0f));

    // Per-channel LFO params: prefix v=Volume, d=Duty, p=Pitch, f=Fine
    static constexpr const char* prefixes[NUM_CHANNELS] = { "v", "d", "p", "f" };
    static constexpr const char* chNames[NUM_CHANNELS]  = { "Volume", "Duty", "Pitch", "Fine" };
    for (int ch = 0; ch < NUM_CHANNELS; ++ch)
    {
        juce::String px = prefixes[ch];
        juce::String nm = chNames[ch];
        // Step values
        for (int s = 0; s < maxLFOSteps; ++s)
            params.push_back(std::make_unique<juce::AudioParameterFloat>(
                px + "step" + juce::String(s), nm + " Step " + juce::String(s),
                0.0f, 1.0f, 1.0f));
        params.push_back(std::make_unique<juce::AudioParameterInt>  (px + "lfoSteps",  nm + " LFO Steps",  1, maxLFOSteps, 4));
        params.push_back(std::make_unique<juce::AudioParameterInt>  (px + "loopPoint", nm + " Loop Point", 0, maxLFOSteps - 1, 0));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(px + "stepTime",  nm + " Step Time",  10.0f, 2000.0f, 100.0f));
        params.push_back(std::make_unique<juce::AudioParameterBool> (px + "tempoSync", nm + " Tempo Sync", false));
    }

    return { params.begin(), params.end() };
}

SneezeAudioProcessor::~SneezeAudioProcessor() {}

const juce::String SneezeAudioProcessor::getName() const { return JucePlugin_Name; }
bool SneezeAudioProcessor::acceptsMidi() const  { return true; }
bool SneezeAudioProcessor::producesMidi() const { return false; }
bool SneezeAudioProcessor::isMidiEffect() const { return false; }
double SneezeAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int SneezeAudioProcessor::getNumPrograms()                              { return 1; }
int SneezeAudioProcessor::getCurrentProgram()                           { return 0; }
void SneezeAudioProcessor::setCurrentProgram (int)                      {}
const juce::String SneezeAudioProcessor::getProgramName (int)           { return {}; }
void SneezeAudioProcessor::changeProgramName (int, const juce::String&) {}

void SneezeAudioProcessor::prepareToPlay(double sr, int) {

  if (!triTableReady) {
    for (int step = 0; step < 32; ++step) {
      for (int repeat = 0; repeat < 16; ++repeat) {
        triTable[step * 16 + repeat] = triSteps[step];
      }
    }
    triTableReady = true;
  }

    currentSampleRate = sr;

    for (int voiceIndex = 0; voiceIndex < MAX_VOICES; ++voiceIndex)
    {
        voices[voiceIndex].phase         = 0.0;
        voices[voiceIndex].frequency     = 0.0;
        voices[voiceIndex].targetFreq    = 0.0;
        voices[voiceIndex].portaFreq     = 0.0;
        voices[voiceIndex].noteIsOn      = false;
        voices[voiceIndex].midiNote      = -1;
        voices[voiceIndex].noiseLFSR     = 1;
        voices[voiceIndex].noisePhaseAcc = 0.0;
        voices[voiceIndex].envStage      = EnvStage::Idle;
        voices[voiceIndex].envLevel      = 0.0f;
    }

    C1.prepare((float)sr);
    for (int ch = 0; ch < NUM_CHANNELS; ++ch) {
        currentLFOStep[ch]       = 0;
        samplesUntilNextStep[ch] = 0.0;
    }
}


double SneezeAudioProcessor::computeStepSamples (float stepTimeMs, bool tempoSync, double bpm) const
{
    if (tempoSync && bpm > 0.0)
    {
        static constexpr float divisions[] = { 1.0f/32, 1.0f/16, 1.0f/8, 1.0f/4, 1.0f/2, 1.0f };
        int idx = juce::jlimit(0, 5, (int)(stepTimeMs / (2000.0f / 5.0f)));
        return (divisions[idx] / (bpm / 60.0)) * currentSampleRate;
    }
    return (stepTimeMs / 1000.0) * currentSampleRate;
}

void SneezeAudioProcessor::releaseResources() {}

bool SneezeAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return true;
}

void SneezeAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    float masterVol = apvts.getRawParameterValue("masterVolume")->load();
    float baseDuty  = apvts.getRawParameterValue("duty")->load();
    int   waveType  = (int) apvts.getRawParameterValue("waveType")->load();
    bool  nesFilter = apvts.getRawParameterValue("nesFilter")->load() > 0.5f;
    bool  legato     = apvts.getRawParameterValue("legato")->load() > 0.5f;
    bool  porta      = apvts.getRawParameterValue("portamento")->load() > 0.5f;
    float portaSpd   = apvts.getRawParameterValue("portaSpeed")->load();


    //tempo sync from daw
    double bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm())
                bpm = *b;

    int voiceMode = (int)apvts.getRawParameterValue("voiceMode")->load();

    for (const auto meta : midiMessages)
    {
        auto msg = meta.getMessage();
        if (msg.isNoteOn()) {
          //mono voice allows for portamento and legato
            if (voiceMode == 1)
            {
                Voice& voice = voices[0];
                if (legato && voice.noteIsOn)
                {
                    voice.targetFreq = juce::MidiMessage::getMidiNoteInHertz(msg.getNoteNumber());
                    voice.midiNote   = msg.getNoteNumber();
                }
                else
                {
                    if (voice.envStage == EnvStage::Idle)
                        voice.phase = 0.0;
                    voice.noiseLFSR     = 1;
                    voice.noisePhaseAcc = 0.0;
                    voice.midiNote      = msg.getNoteNumber();
                    voice.targetFreq    = juce::MidiMessage::getMidiNoteInHertz(voice.midiNote);
                    voice.portaFreq     = voice.noteIsOn ? voice.portaFreq : voice.targetFreq;
                    voice.envStage      = EnvStage::Attack;
                }
                voice.noteIsOn = true;
            } else {
              //poly up to 8 voices, replace oldest held note, organized as a list.
                int freeVoice = -1;
                for (int v = 0; v < MAX_VOICES; ++v)
                    if (!voices[v].noteIsOn) { freeVoice = v; break; }
                if (freeVoice == -1) freeVoice = 0;

                Voice& voice        = voices[freeVoice];
                // reset phase if voice hasn't been played, fixes the click issue on triangle and sine
                if (voice.envStage == EnvStage::Idle)
                    voice.phase = 0.0;
                voice.noiseLFSR     = 1;
                voice.noisePhaseAcc = 0.0;
                voice.midiNote      = msg.getNoteNumber();
                voice.targetFreq    = juce::MidiMessage::getMidiNoteInHertz(voice.midiNote);
                voice.portaFreq     = voice.targetFreq;
                voice.envStage      = EnvStage::Attack;
                voice.noteIsOn      = true;
            }
        }
        else if (msg.isNoteOff())
        {
            for (int v = 0; v < MAX_VOICES; ++v)
                if (voices[v].midiNote == msg.getNoteNumber() && voices[v].noteIsOn)
                    voices[v].envStage = EnvStage::Release;
        }
    }

    bool anyActive = false;
    for (int v = 0; v < MAX_VOICES; ++v)
        if (voices[v].noteIsOn) { anyActive = true; break; }
    if (!anyActive) return;

    // Per-channel LFO prefixes
    static constexpr const char* px[NUM_CHANNELS] = { "v", "d", "p", "f" };

    // Advance all 4 LFO sequencers once per block
    float lfoVal[NUM_CHANNELS];
    for (int ch = 0; ch < NUM_CHANNELS; ++ch)
    {
        int   steps   = juce::jlimit(1, maxLFOSteps, (int)apvts.getRawParameterValue(juce::String(px[ch]) + "lfoSteps")->load());
        int   loop    = juce::jlimit(0, steps - 1,   (int)apvts.getRawParameterValue(juce::String(px[ch]) + "loopPoint")->load());
        float stTime  = apvts.getRawParameterValue(juce::String(px[ch]) + "stepTime")->load();
        bool  tSync   = apvts.getRawParameterValue(juce::String(px[ch]) + "tempoSync")->load() > 0.5f;

        samplesUntilNextStep[ch] -= buffer.getNumSamples();
        if (samplesUntilNextStep[ch] <= 0.0)
        {
            currentLFOStep[ch] = (currentLFOStep[ch] + 1) % steps;
            if (currentLFOStep[ch] < loop) currentLFOStep[ch] = loop;
            samplesUntilNextStep[ch] = computeStepSamples(stTime, tSync, bpm);
        }

        lfoVal[ch] = apvts.getRawParameterValue(juce::String(px[ch]) + "step" + juce::String(currentLFOStep[ch]))->load();
    }

    // ch0=volume scale, ch1=duty offset, ch2=pitch semitones +-12, ch3=fine cents +-100
    float volScale    = lfoVal[0];
    float dutyOffset  = (lfoVal[1] - 0.5f) * 0.4f;   // +-0.2 duty shift
    float pitchSemi   = (lfoVal[2] - 0.5f) * 24.0f;  // +-12 semitones
    float fineCents   = (lfoVal[3] - 0.5f) * 200.0f; // +-100 cents

    float effectiveDuty = juce::jlimit(0.01f, 0.99f, baseDuty + dutyOffset);
    double pitchMult    = std::pow(2.0, (pitchSemi + fineCents / 100.0) / 12.0);

    float attackMs  = apvts.getRawParameterValue("attack") ->load();
    float decayMs   = apvts.getRawParameterValue("decay")  ->load();
    float sustainLv = apvts.getRawParameterValue("sustain")->load();
    float releaseMs = apvts.getRawParameterValue("release")->load();

    // Convert ms to per-sample increment purely to avoid dividing by 0 so it doesnt crash
    float attackInc  = attackMs  > 0.0f ? 1.0f / (attackMs  * 0.001f * (float)currentSampleRate) : 1.0f;
    float decayInc   = decayMs   > 0.0f ? 1.0f / (decayMs   * 0.001f * (float)currentSampleRate) : 1.0f;
    float releaseInc = releaseMs > 0.0f ? 1.0f / (releaseMs * 0.001f * (float)currentSampleRate) : 1.0f;
    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        float sampleMix    = 0.0f;
        int   activeVoices = 0;

        for (int voiceIndex = 0; voiceIndex < MAX_VOICES; ++voiceIndex)
        {
            Voice& voice = voices[voiceIndex];
            if (!voice.noteIsOn) continue;
            ++activeVoices;

            double freq = voice.targetFreq * pitchMult;

            if (porta)
            {
                double glideCoeff = std::exp(-1.0 / (portaSpd / 1000.0 * currentSampleRate));
                voice.portaFreq   = voice.targetFreq + (voice.portaFreq - voice.targetFreq) * glideCoeff;
                freq              = voice.portaFreq * pitchMult;
            }

            double phaseIncrement = freq / currentSampleRate;

            //raw is raw output, without filtering from nes filter.
            float raw = 0.0f;
            if (waveType == 0) //pulse wave from using subtractive saw wave synthesis, the method used in ricoh 2A03
            {
                double phase2 = voice.phase - effectiveDuty;
                if (phase2 < 0.0) phase2 += 1.0;
                double saw1 = (2.0 * voice.phase - 1.0) - polyblep(voice.phase, phaseIncrement);
                double saw2 = (2.0 * phase2 - 1.0)      - polyblep(phase2,      phaseIncrement);
                raw = 0.5f * (float)(saw1 - saw2) * masterVol * volScale;
            }
            else if (waveType == 1) //triangle wave using organic tri table for variation
            {
                float tablePosition = (float)(voice.phase * 512.0);
                int   sampleIndex   = (int)tablePosition % 512;
                int   nextIndex     = (sampleIndex + 1) % 512;
                float interpolant   = tablePosition - (int)tablePosition;
                float triSample     = triTable[sampleIndex] + interpolant * (triTable[nextIndex] - triTable[sampleIndex]);
                raw = triSample * masterVol * volScale;
            }
            else if (waveType == 2) //noise on a LFSR step based synthesis method
            {
                voice.noisePhaseAcc += phaseIncrement;
                if (voice.noisePhaseAcc >= 1.0)
                {
                    voice.noisePhaseAcc -= 1.0;
                    uint16_t bit    = (voice.noiseLFSR ^ (voice.noiseLFSR >> 1)) & 1;
                    voice.noiseLFSR = (uint16_t)((voice.noiseLFSR >> 1) | (bit << 14));
                }
                raw = (voice.noiseLFSR & 1) ? (masterVol * volScale) : -(masterVol * volScale);
            }
            else if (waveType == 3) // basic sine wave, not part of original nes sound, but nice to have for computer music
            {
                raw = (float)(std::sin(voice.phase * juce::MathConstants<double>::twoPi) * masterVol * volScale);
            }

            // ADSR envelope
            switch (voice.envStage)
            {
                case EnvStage::Attack:
                    voice.envLevel += attackInc;
                    if (voice.envLevel >= 1.0f) { voice.envLevel = 1.0f; voice.envStage = EnvStage::Decay; }
                    break;
                case EnvStage::Decay:
                    voice.envLevel -= decayInc;
                    if (voice.envLevel <= sustainLv) { voice.envLevel = sustainLv; voice.envStage = EnvStage::Sustain; }
                    break;
                case EnvStage::Sustain:
                    voice.envLevel = sustainLv;
                    break;
                case EnvStage::Release:
                    voice.envLevel -= releaseInc;
                    if (voice.envLevel <= 0.0f)
                    {
                        voice.envLevel  = 0.0f;
                        voice.envStage  = EnvStage::Idle;
                        voice.noteIsOn  = false;
                    }
                    break;
                case EnvStage::Idle:
                    voice.envLevel = 0.0f;
                    break;
            }

            //mix of raw with adsr pre nes filtering
            sampleMix += raw * voice.envLevel;

            voice.phase += phaseIncrement;
            if (voice.phase >= 1.0) voice.phase -= 1.0;
        }

        float normalised = sampleMix;

        if (nesFilter)
        {
            Vs.setVoltage(normalised);
            Vs.incident(S1.reflected());
            S1.incident(Vs.reflected());
            normalised = chowdsp::wdft::voltage<float>(C1);
        }
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.getWritePointer(ch)[sample] = normalised;
    }
}

bool SneezeAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* SneezeAudioProcessor::createEditor()
{
    return new SneezeAudioProcessorEditor ( *this);
}

void SneezeAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary(*xml, destData);
}

void SneezeAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SneezeAudioProcessor();
}
