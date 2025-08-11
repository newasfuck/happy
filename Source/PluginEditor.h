#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class HappyAccidentAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit HappyAccidentAudioProcessorEditor (HappyAccidentAudioProcessor&);
    ~HappyAccidentAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    HappyAccidentAudioProcessor& p;

    juce::ComboBox noteDiv, key, scale, factoryPresets, userPresets;
    juce::ToggleButton dotted {"Dotted"}, triplet {"Triplet"}, quantize {"Quantize"}, freeze {"Freeze"}, crunchOn {"Crunch"};
    juce::Slider feedback, mix, width, swellProb, swellAmt, swellDecay, driftPerBar, glideTime, semitoneSpan, rvSize, rvDamp, rvMix, bitDepth, noiseAmt, morph;
    juce::TextButton loadFactory {"Load Factory"}, saveUser {"Save User"}, loadUser {"Load User"}, storeA {"Store A"}, storeB {"Store B"};
    juce::TextEditor userName;

    using APVTS = juce::AudioProcessorValueTreeState;
    std::unique_ptr<APVTS::ComboBoxAttachment> noteDivA, keyA, scaleA;
    std::unique_ptr<APVTS::ButtonAttachment> dottedA, tripletA, quantizeA, freezeA, crunchOnA;
    std::unique_ptr<APVTS::SliderAttachment> feedbackA, mixA, widthA, swellProbA, swellAmtA, swellDecayA, driftPerBarA, glideTimeA, semitoneSpanA, rvSizeA, rvDampA, rvMixA, bitDepthA, noiseAmtA, morphA;

    void knob (juce::Slider& s, const juce::String& name);
    void rebuildUserList();
};
