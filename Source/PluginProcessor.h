#pragma once
#include <JuceHeader.h>
#include <random>
#include <map>

class HappyAccidentAudioProcessor : public juce::AudioProcessor
{
public:
    HappyAccidentAudioProcessor();
    ~HappyAccidentAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "HappyAccident"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts { *this, nullptr, "PARAMS", createParameterLayout() };

    juce::StringArray getFactoryPresetNames() const;
    void loadFactoryPreset (int index);
    void saveUserPreset (const juce::String& name);
    juce::StringArray getUserPresetNames() const;
    void loadUserPreset (const juce::String& name);

    void storeSnapshotA();
    void storeSnapshotB();
    void setMorph (float t);

private:
    struct DelayLine {
        void prepare (double sr, double maxSec);
        float processSample (int ch, float in, float delaySamps, float feedback, bool freeze,
                             double readRatio, bool crunchOn, float bitDepth, float noiseAmt, std::mt19937& rng);
        std::vector<float> buf[2]; int w=0; double readPos=0.0, readLag=16.0; double sr=48000.0;
    } delay;

    juce::dsp::Reverb rv; juce::dsp::Reverb::Parameters rp{};

    juce::AudioPlayHead* ph=nullptr; juce::AudioPlayHead::CurrentPositionInfo pos{};
    double bpm=120.0, spb=48000.0*60.0/120.0;

    std::mt19937 rng{0xC0FFEE}; std::uniform_real_distribution<float> uni{0.0f,1.0f};
    float swell=0.0f;

    juce::dsp::SmoothedValue<float> sFeedback, sMix, sWidth, sDelaySamps;
    juce::dsp::SmoothedValue<double> sReadRatio;

    std::map<juce::String, juce::ValueTree> userPresets;
    juce::StringArray factory;
    juce::ValueTree snapA, snapB;

    double computeDelaySamples() const;
    void maybeSwell();
    void maybeDrift();
    int chooseScaleSemitone() const;
    static void setRv(juce::dsp::Reverb::Parameters& p, float size, float damp, float mix);
    juce::ValueTree capture() const;
    void applyMorph (const juce::ValueTree& A, const juce::ValueTree& B, float t);
};
