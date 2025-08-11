#include "PluginEditor.h"

HappyAccidentAudioProcessorEditor::HappyAccidentAudioProcessorEditor (HappyAccidentAudioProcessor& proc)
: AudioProcessorEditor (&proc), p (proc)
{
    setSize (840, 520);

    auto& apvts = p.apvts;

    noteDiv.addItemList (juce::StringArray {"1/1","1/2","1/4","1/8","1/16","1/32"}, 1);
    key.addItemList  (juce::StringArray {"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"}, 1);
    scale.addItemList(juce::StringArray {"Major","Minor","Pentatonic"}, 1);
    addAndMakeVisible (noteDiv); addAndMakeVisible (key); addAndMakeVisible (scale);
    addAndMakeVisible (dotted); addAndMakeVisible (triplet); addAndMakeVisible (quantize); addAndMakeVisible (freeze); addAndMakeVisible (crunchOn);

    noteDivA = std::make_unique<APVTS::ComboBoxAttachment> (apvts, "noteDiv", noteDiv);
    keyA     = std::make_unique<APVTS::ComboBoxAttachment> (apvts, "key", key);
    scaleA   = std::make_unique<APVTS::ComboBoxAttachment> (apvts, "scale", scale);
    dottedA  = std::make_unique<APVTS::ButtonAttachment> (apvts, "dotted", dotted);
    tripletA = std::make_unique<APVTS::ButtonAttachment> (apvts, "triplet", triplet);
    quantizeA= std::make_unique<APVTS::ButtonAttachment> (apvts, "quantize", quantize);
    freezeA  = std::make_unique<APVTS::ButtonAttachment> (apvts, "freeze", freeze);
    crunchOnA= std::make_unique<APVTS::ButtonAttachment> (apvts, "crunchOn", crunchOn);

    knob(feedback,"Feedback"); knob(mix,"Mix"); knob(width,"Width");
    knob(swellProb,"Swell Prob"); knob(swellAmt,"Swell Amt"); knob(swellDecay,"Swell Decay");
    knob(driftPerBar,"Drifts/Bar"); knob(glideTime,"Glide ms"); knob(semitoneSpan,"\xC2\xB1st");
    knob(rvSize,"Rv Size"); knob(rvDamp,"Rv Damp"); knob(rvMix,"Rv Mix");
    knob(bitDepth,"BitDepth"); knob(noiseAmt,"Noise"); knob(morph,"Morph");

    feedbackA   = std::make_unique<APVTS::SliderAttachment> (apvts, "feedback", feedback);
    mixA        = std::make_unique<APVTS::SliderAttachment> (apvts, "mix", mix);
    widthA      = std::make_unique<APVTS::SliderAttachment> (apvts, "width", width);
    swellProbA  = std::make_unique<APVTS::SliderAttachment> (apvts, "swellProb", swellProb);
    swellAmtA   = std::make_unique<APVTS::SliderAttachment> (apvts, "swellAmt", swellAmt);
    swellDecayA = std::make_unique<APVTS::SliderAttachment> (apvts, "swellDecay", swellDecay);
    driftPerBarA= std::make_unique<APVTS::SliderAttachment> (apvts, "driftPerBar", driftPerBar);
    glideTimeA  = std::make_unique<APVTS::SliderAttachment> (apvts, "glideTime", glideTime);
    semitoneSpanA=std::make_unique<APVTS::SliderAttachment> (apvts, "semitoneSpan", semitoneSpan);
    rvSizeA     = std::make_unique<APVTS::SliderAttachment> (apvts, "rvSize", rvSize);
    rvDampA     = std::make_unique<APVTS::SliderAttachment> (apvts, "rvDamp", rvDamp);
    rvMixA      = std::make_unique<APVTS::SliderAttachment> (apvts, "rvMix", rvMix);
    bitDepthA   = std::make_unique<APVTS::SliderAttachment> (apvts, "bitDepth", bitDepth);
    noiseAmtA   = std::make_unique<APVTS::SliderAttachment> (apvts, "noiseAmt", noiseAmt);
    morphA      = std::make_unique<APVTS::SliderAttachment> (apvts, "morph", morph);

    // Presets
    addAndMakeVisible(factoryPresets); addAndMakeVisible(loadFactory);
    addAndMakeVisible(userPresets); addAndMakeVisible(userName); addAndMakeVisible(saveUser); addAndMakeVisible(loadUser);
    addAndMakeVisible(storeA); addAndMakeVisible(storeB);
    auto f = p.getFactoryPresetNames(); for (int i=0;i<f.size();++i) factoryPresets.addItem(f[i], i+1);

    loadFactory.onClick = [this]{ int i=factoryPresets.getSelectedItemIndex(); if(i<0) i=0; p.loadFactoryPreset(i); };
    saveUser.onClick = [this]{ auto nm=userName.getText().trim(); if(nm.isNotEmpty()){ p.saveUserPreset(nm); rebuildUserList(); } };
    loadUser.onClick = [this]{ int i=userPresets.getSelectedItemIndex(); if(i>=0) p.loadUserPreset(userPresets.getItemText(i)); };
    storeA.onClick = [this]{ p.storeSnapshotA(); };
    storeB.onClick = [this]{ p.storeSnapshotB(); };

    rebuildUserList();
}

void HappyAccidentAudioProcessorEditor::rebuildUserList(){
    userPresets.clear();
    auto names = p.getUserPresetNames();
    for (int i=0;i<names.size();++i) userPresets.addItem(names[i], i+1);
}

void HappyAccidentAudioProcessorEditor::knob (juce::Slider& s, const juce::String& name){
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,64,18);
    s.setName(name); addAndMakeVisible(s);
}

void HappyAccidentAudioProcessorEditor::paint (juce::Graphics& g){
    g.fillAll(juce::Colours::black);
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(16.0f));
    g.drawFittedText("HappyAccident — Delay/Reverb/Accidents", getLocalBounds().removeFromTop(24), juce::Justification::centred, 1);
}

void HappyAccidentAudioProcessorEditor::resized(){
    auto r = getLocalBounds().reduced(10);
    auto row = r.removeFromTop(36);
    noteDiv.setBounds(row.removeFromLeft(90));
    dotted.setBounds(row.removeFromLeft(80));
    triplet.setBounds(row.removeFromLeft(80));
    freeze.setBounds(row.removeFromLeft(80));
    crunchOn.setBounds(row.removeFromLeft(90));

    row = r.removeFromTop(36);
    key.setBounds(row.removeFromLeft(80));
    scale.setBounds(row.removeFromLeft(120));
    quantize.setBounds(row.removeFromLeft(100));
    factoryPresets.setBounds(row.removeFromLeft(160));
    loadFactory.setBounds(row.removeFromLeft(110));
    userPresets.setBounds(row.removeFromLeft(160));
    userName.setBounds(row.removeFromLeft(140));
    saveUser.setBounds(row.removeFromLeft(90));
    loadUser.setBounds(row.removeFromLeft(90));
    storeA.setBounds(row.removeFromLeft(80));
    storeB.setBounds(row.removeFromLeft(80));

    auto grid = r.reduced(6);
    int colW = grid.getWidth()/7; int rowH=110;
    auto place=[&](juce::Component& c,int col,int rr){
        c.setBounds(grid.getX()+col*colW+6, grid.getY()+rr*rowH+6, colW-12, rowH-12);
    };
    place(feedback,0,0); place(mix,1,0); place(width,2,0); place(swellProb,3,0); place(swellAmt,4,0); place(swellDecay,5,0); place(morph,6,0);
    place(driftPerBar,0,1); place(glideTime,1,1); place(semitoneSpan,2,1); place(rvSize,3,1); place(rvDamp,4,1); place(rvMix,5,1); place(bitDepth,6,1);
    place(noiseAmt,0,2);
}
