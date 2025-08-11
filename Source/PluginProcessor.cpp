#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

static const juce::StringArray noteDiv { "1/1","1/2","1/4","1/8","1/16","1/32" };
static const juce::StringArray keys { "C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B" };
static const juce::StringArray scales { "Major","Minor","Pentatonic" };

// DelayLine
void HappyAccidentAudioProcessor::DelayLine::prepare (double sr_, double maxSec){
    sr = sr_; int N = int(std::ceil(maxSec*sr)); for (int c=0;c<2;++c){ buf[c].assign(N,0.0f);} w=0; readPos=0.0; readLag=16.0;
}
float HappyAccidentAudioProcessor::DelayLine::processSample (int ch, float in, float delaySamps, float feedback, bool freeze,
                                                             double readRatio, bool crunchOn, float bitDepth, float noiseAmt, std::mt19937& rng){
    auto& b = buf[ch]; int N = (int)b.size();
    float fb = b[w] * feedback;
    if (crunchOn){
        float maxV = std::pow(2.0f, juce::jlimit(2.0f, 24.0f, bitDepth)) - 1.0f;
        fb = std::round(fb*maxV)/juce::jmax(1.0f,maxV);
        float n = (float)((int)(rng()&0xFFFF)/32768.0f - 1.0f);
        fb += n * noiseAmt * 0.02f;
    }
    if (!freeze) b[w] = in + fb;
    readPos += readRatio;
    double ideal = double(w) - delaySamps - readLag - readPos;
    while (ideal<0) ideal+=N; while (ideal>=N) ideal-=N;
    int i0 = int(std::floor(ideal)); int i1=(i0+1)%N; float frac=float(ideal - i0);
    float y = juce::jmap(frac, b[i0], b[i1]);
    w = (w+1)%N; return y;
}

// Parameters
juce::AudioProcessorValueTreeState::ParameterLayout HappyAccidentAudioProcessor::createParameterLayout(){
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back (std::make_unique<AudioParameterChoice>("noteDiv","Note Division",noteDiv,3));
    p.push_back (std::make_unique<AudioParameterBool>("dotted","Dotted",false));
    p.push_back (std::make_unique<AudioParameterBool>("triplet","Triplet",false));
    p.push_back (std::make_unique<AudioParameterFloat>("feedback","Feedback", NormalisableRange<float>(0.0f,0.98f,0.001f),0.45f));
    p.push_back (std::make_unique<AudioParameterFloat>("mix","Mix",0.0f,1.0f,0.35f));
    p.push_back (std::make_unique<AudioParameterFloat>("width","Width",0.0f,1.0f,0.8f));
    p.push_back (std::make_unique<AudioParameterBool>("freeze","Freeze",false));

    p.push_back (std::make_unique<AudioParameterFloat>("swellProb","Swell Prob/Beat", NormalisableRange<float>(0.0f,1.0f,0.001f),0.15f));
    p.push_back (std::make_unique<AudioParameterFloat>("swellAmt","Swell Amount", NormalisableRange<float>(0.0f,1.0f,0.001f),0.5f));
    p.push_back (std::make_unique<AudioParameterFloat>("swellDecay","Swell Decay (s)", NormalisableRange<float>(0.05f,4.0f,0.001f,0.35f),1.0f));

    p.push_back (std::make_unique<AudioParameterFloat>("driftPerBar","Drifts/Bar", NormalisableRange<float>(0.0f,8.0f,1.0f),2.0f));
    p.push_back (std::make_unique<AudioParameterFloat>("glideTime","Glide (ms)", NormalisableRange<float>(5.0f,600.0f,1.0f,0.35f),120.0f));
    p.push_back (std::make_unique<AudioParameterChoice>("key","Key",keys,0));
    p.push_back (std::make_unique<AudioParameterChoice>("scale","Scale",scales,0));
    p.push_back (std::make_unique<AudioParameterBool>("quantize","Quantize",true));
    p.push_back (std::make_unique<AudioParameterFloat>("semitoneSpan","Max Drift (\xC2\xB1st)", NormalisableRange<float>(0.0f,12.0f,1.0f),7.0f));

    p.push_back (std::make_unique<AudioParameterFloat>("rvSize","Reverb Size",0.0f,1.0f,0.5f));
    p.push_back (std::make_unique<AudioParameterFloat>("rvDamp","Reverb Damping",0.0f,1.0f,0.4f));
    p.push_back (std::make_unique<AudioParameterFloat>("rvMix","Reverb Mix",0.0f,1.0f,0.25f));

    p.push_back (std::make_unique<AudioParameterBool>("crunchOn","Crunch On",false));
    p.push_back (std::make_unique<AudioParameterFloat>("bitDepth","Bit Depth", NormalisableRange<float>(2.0f,16.0f,1.0f),8.0f));
    p.push_back (std::make_unique<AudioParameterFloat>("noiseAmt","Noise",0.0f,1.0f,0.1f));

    p.push_back (std::make_unique<AudioParameterInt>("seed","Seed",0,1000000,1337));
    p.push_back (std::make_unique<AudioParameterFloat>("morph","Morph A<->B",0.0f,1.0f,0.0f));
    return { p.begin(), p.end() };
}

// Core
HappyAccidentAudioProcessor::HappyAccidentAudioProcessor()
: juce::AudioProcessor (BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                         .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    sFeedback.reset(44100.0,0.02); sMix.reset(44100.0,0.02); sWidth.reset(44100.0,0.02);
    sDelaySamps.reset(44100.0,0.05); sReadRatio.reset(44100.0,0.12);
    factory.addArray({"Init Clean","Shimmer Tape","Drifty Pad","Lo-Fi Mood","Gated Echo"});
}

bool HappyAccidentAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const {
    return (l.getMainOutputChannelSet()==juce::AudioChannelSet::mono() ||
            l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo()) &&
           (l.getMainOutputChannelSet()==l.getMainInputChannelSet());
}

void HappyAccidentAudioProcessor::prepareToPlay (double sampleRate, int) {
    delay.prepare(sampleRate, 4.0);
    rv.reset(); rp={}; rv.setParameters(rp);
    sReadRatio.setCurrentAndTargetValue(1.0);
    ph = getPlayHead(); bpm=120.0; spb = sampleRate*60.0/juce::jmax(1.0, bpm);
    rng.seed((unsigned)apvts.getRawParameterValue("seed")->load()); swell=0.0f;
    snapA = capture(); snapB = capture();
}

double HappyAccidentAudioProcessor::computeDelaySamples() const {
    int idx = apvts.getRawParameterValue("noteDiv")->load();
    bool dotted = apvts.getRawParameterValue("dotted")->load()>0.5f;
    bool trip = apvts.getRawParameterValue("triplet")->load()>0.5f;
    double beats = (idx==0?4.0:idx==1?2.0:idx==2?1.0:idx==3?0.5:idx==4?0.25:0.125);
    if (dotted) beats*=1.5; if (trip) beats*=(2.0/3.0);
    return (60.0/bpm)*beats*getSampleRate();
}

int HappyAccidentAudioProcessor::chooseScaleSemitone() const {
    int keyIdx=apvts.getRawParameterValue("key")->load();
    int sc=apvts.getRawParameterValue("scale")->load();
    int span=(int)apvts.getRawParameterValue("semitoneSpan")->load();
    static const int maj[]={0,2,4,5,7,9,11,12}, min[]={0,2,3,5,7,8,10,12}, pen[]={0,3,5,7,10,12};
    const int* a = (sc==0?maj:sc==1?min:pen); int len=(sc==2?6:8);
    int base = a[rng()%len]; int semi = base + keyIdx;
    int sign = (rng()&1)?1:-1; int extra = (span>0)?(rng()%(span+1)):0;
    return juce::jlimit(-span, span, sign*extra + (semi%12));
}

void HappyAccidentAudioProcessor::maybeSwell(){
    float prob = apvts.getRawParameterValue("swellProb")->load(); if (prob<=0.0f) return;
    double beatsBlock = double(getBlockSize())/spb;
    float pBlock = juce::jlimit(0.0f,1.0f, prob*float(beatsBlock));
    if (uni(rng) < pBlock){ float amt = apvts.getRawParameterValue("swellAmt")->load(); swell = juce::jmax(swell, amt); }
    float decay = apvts.getRawParameterValue("swellDecay")->load();
    float a = std::exp(- float(getBlockSize())/float(getSampleRate()) / juce::jmax(0.01f, decay));
    swell *= a;
}

void HappyAccidentAudioProcessor::maybeDrift(){
    float perBar = apvts.getRawParameterValue("driftPerBar")->load(); if (perBar<=0.0f) return;
    double secPB = 60.0/bpm; double secBar = secPB*4.0; double evPS = perBar/secBar;
    double pBlock = juce::jlimit(0.0,1.0, evPS * (double(getBlockSize())/getSampleRate()));
    if (uni(rng) < pBlock){
        bool quant = apvts.getRawParameterValue("quantize")->load()>0.5f;
        int semi = quant? chooseScaleSemitone() : ((rng()%25)-12);
        double ratio = std::pow(2.0, semi/12.0);
        float glide = apvts.getRawParameterValue("glideTime")->load();
        sReadRatio.reset(getSampleRate(), juce::jmax(0.001, double(glide)/1000.0));
        sReadRatio.setTargetValue(ratio);
    }
}

void HappyAccidentAudioProcessor::setRv(juce::dsp::Reverb::Parameters& p, float s,float d,float m){
    p.roomSize=juce::jlimit(0.0f,1.0f,s); p.damping=juce::jlimit(0.0f,1.0f,d);
    p.wetLevel=juce::jlimit(0.0f,1.0f,m); p.dryLevel=1.0f - p.wetLevel*0.8f; p.width=1.0f; p.freezeMode=0.0f;
}

void HappyAccidentAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& m){
    juce::ignoreUnused(m); juce::ScopedNoDenormals nd;
    if (ph && ph->getCurrentPosition(pos)) if (pos.bpm>0.0) bpm=pos.bpm; spb = getSampleRate()*60.0/juce::jmax(1.0,bpm);

    // A/B morph
    float t = apvts.getRawParameterValue("morph")->load();
    applyMorph(snapA, snapB, t);

    sFeedback.setTargetValue(apvts.getRawParameterValue("feedback")->load());
    sMix.setTargetValue(apvts.getRawParameterValue("mix")->load());
    sWidth.setTargetValue(apvts.getRawParameterValue("width")->load());
    sDelaySamps.setTargetValue((float)computeDelaySamples());
    setRv(rp,
          apvts.getRawParameterValue("rvSize")->load(),
          apvts.getRawParameterValue("rvDamp")->load(),
          apvts.getRawParameterValue("rvMix")->load());
    rv.setParameters(rp);

    maybeSwell(); maybeDrift();

    bool freeze = apvts.getRawParameterValue("freeze")->load()>0.5f;
    bool crunch = apvts.getRawParameterValue("crunchOn")->load()>0.5f;
    float bitD = apvts.getRawParameterValue("bitDepth")->load();
    float noise = apvts.getRawParameterValue("noiseAmt")->load();

    int N = buffer.getNumSamples(); int chs = juce::jmin(2, getTotalNumInputChannels());
    juce::AudioBuffer<float> wet(2,N); wet.clear();

    for (int n=0;n<N;++n){
        float fbBase = sFeedback.getNextValue();
        float mix = sMix.getNextValue();
        float width = sWidth.getNextValue();
        float fb = juce::jlimit(0.0f,0.99f, fbBase + swell*(1.0f-fbBase));
        float dS = sDelaySamps.getNextValue();
        double ratio = sReadRatio.getNextValue();

        float inL = buffer.getReadPointer(0)[n];
        float inR = (chs>1? buffer.getReadPointer(1)[n]: inL);
        float mid = 0.5f*(inL+inR), side=(inL-inR)*width; inL=mid+side; inR=mid-side;

        float yL = delay.processSample(0, inL, dS, fb, freeze, ratio, crunch, bitD, noise, rng);
        float yR = delay.processSample(1, inR, dS, fb, freeze, ratio, crunch, bitD, noise, rng);
        wet.getWritePointer(0)[n]=yL; wet.getWritePointer(1)[n]=yR;
    }

    juce::dsp::AudioBlock<float> wb(wet); juce::dsp::ProcessContextReplacing<float> ctx(wb); rv.process(ctx);

    float mix = apvts.getRawParameterValue("mix")->load();
    for (int c=0;c<buffer.getNumChannels();++c){
        auto* o=buffer.getWritePointer(c); auto* wptr=wet.getReadPointer(c);
        for (int n=0;n<N;++n) o[n]=o[n]*(1.0f-mix)+wptr[n]*mix;
    }
}

// Presets & Morph
juce::StringArray HappyAccidentAudioProcessor::getFactoryPresetNames() const { return factory; }

void HappyAccidentAudioProcessor::loadFactoryPreset (int i){
    i = juce::jlimit(0, factory.size()-1, i);
    auto setF=[&](const juce::String& id,float v){ if(auto* p=apvts.getParameter(id)) p->setValueNotifyingHost(v); };
    auto setC=[&](const juce::String& id,int idx){ if(auto* p=dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(id))) p->operator=(idx); };
    auto setB=[&](const juce::String& id,bool b){ if(auto* p=dynamic_cast<juce::AudioParameterBool*>(apvts.getParameter(id))) p->operator=(b); };

    switch(i){
        case 0: // Init Clean
            setC("noteDiv",3); setB("dotted",false); setB("triplet",false);
            setF("feedback",0.35f); setF("mix",0.25f); setF("width",0.7f);
            setF("swellProb",0.05f); setF("swellAmt",0.2f); setF("swellDecay",0.4f);
            setF("driftPerBar",0.0f); setF("glideTime",0.1f); setC("key",0); setC("scale",0); setB("quantize",true); setF("semitoneSpan",0.25f);
            setF("rvSize",0.4f); setF("rvDamp",0.3f); setF("rvMix",0.2f); setB("crunchOn",false); setF("bitDepth",0.5f); setF("noiseAmt",0.0f);
            break;
        case 1: // Shimmer Tape
            setC("noteDiv",2); setB("dotted",true); setB("triplet",false);
            setF("feedback",0.6f); setF("mix",0.4f); setF("width",0.9f);
            setF("swellProb",0.2f); setF("swellAmt",0.6f); setF("swellDecay",0.6f);
            setF("driftPerBar",0.5f); setF("glideTime",0.3f); setC("key",9); setC("scale",0); setB("quantize",true); setF("semitoneSpan",0.6f);
            setF("rvSize",0.75f); setF("rvDamp",0.3f); setF("rvMix",0.35f); setB("crunchOn",false); setF("bitDepth",0.6f); setF("noiseAmt",0.05f);
            break;
        case 2: // Drifty Pad
            setC("noteDiv",0); setB("dotted",false); setB("triplet",false);
            setF("feedback",0.7f); setF("mix",0.5f); setF("width",0.8f);
            setF("swellProb",0.1f); setF("swellAmt",0.5f); setF("swellDecay",0.8f);
            setF("driftPerBar",2.0f); setF("glideTime",0.4f); setC("key",5); setC("scale",1); setB("quantize",true); setF("semitoneSpan",0.8f);
            setF("rvSize",0.85f); setF("rvDamp",0.4f); setF("rvMix",0.4f); setB("crunchOn",false); setF("bitDepth",0.5f); setF("noiseAmt",0.02f);
            break;
        case 3: // Lo-Fi Mood
            setC("noteDiv",3); setB("dotted",true); setB("triplet",false);
            setF("feedback",0.55f); setF("mix",0.45f); setF("width",0.6f);
            setF("swellProb",0.25f); setF("swellAmt",0.65f); setF("swellDecay",0.5f);
            setF("driftPerBar",1.0f); setF("glideTime",0.25f); setC("key",0); setC("scale",2); setB("quantize",true); setF("semitoneSpan",0.5f);
            setF("rvSize",0.6f); setF("rvDamp",0.5f); setF("rvMix",0.3f); setB("crunchOn",true); setF("bitDepth",0.25f); setF("noiseAmt",0.2f);
            break;
        default: // Gated Echo
            setC("noteDiv",4); setB("dotted",false); setB("triplet",true);
            setF("feedback",0.4f); setF("mix",0.35f); setF("width",0.8f);
            setF("swellProb",0.05f); setF("swellAmt",0.4f); setF("swellDecay",0.2f);
            setF("driftPerBar",0.0f); setF("glideTime",0.15f); setC("key",2); setC("scale",0); setB("quantize",true); setF("semitoneSpan",0.3f);
            setF("rvSize",0.45f); setF("rvDamp",0.35f); setF("rvMix",0.2f); setB("crunchOn",false); setF("bitDepth",0.7f); setF("noiseAmt",0.0f);
    }
}

void HappyAccidentAudioProcessor::saveUserPreset (const juce::String& name){ userPresets[name]=capture(); }
juce::StringArray HappyAccidentAudioProcessor::getUserPresetNames() const { juce::StringArray a; for(auto& kv:userPresets)a.add(kv.first); return a; }
void HappyAccidentAudioProcessor::loadUserPreset (const juce::String& name){ auto it=userPresets.find(name); if(it!=userPresets.end()) applyMorph(it->second,it->second,1.0f); }

juce::ValueTree HappyAccidentAudioProcessor::capture() const {
    juce::ValueTree s("SNAP");
    for (int i=0;i<apvts.getNumParameters();++i) if (auto* p=apvts.getParameter(i)) s.setProperty(p->getName(64), p->getValue(), nullptr);
    return s;
}
void HappyAccidentAudioProcessor::applyMorph (const juce::ValueTree& A, const juce::ValueTree& B, float t){
    t=juce::jlimit(0.0f,1.0f,t);
    for (int i=0;i<apvts.getNumParameters();++i){
        if (auto* p=apvts.getParameter(i)){
            juce::Identifier id(p->getName(64));
            float a = (float)A.getProperty(id, p->getValue());
            float b = (float)B.getProperty(id, p->getValue());
            p->setValueNotifyingHost(a + (b-a)*t);
        }
    }
}

// State
void HappyAccidentAudioProcessor::getStateInformation (juce::MemoryBlock& dest){
    auto state = apvts.copyState();
    juce::ValueTree root("STATE"); root.addChild(state,-1,nullptr);
    juce::ValueTree users("USER_PRESETS");
    for (auto& kv:userPresets){ juce::ValueTree p("PRESET"); p.setProperty("name",kv.first,nullptr); p.copyPropertiesFrom(kv.second,nullptr); users.addChild(p,-1,nullptr); }
    root.addChild(users,-1,nullptr);
    juce::ValueTree sa("SNAP_A"); sa.copyPropertiesFrom(snapA,nullptr); root.addChild(sa,-1,nullptr);
    juce::ValueTree sb("SNAP_B"); sb.copyPropertiesFrom(snapB,nullptr); root.addChild(sb,-1,nullptr);
    juce::MemoryOutputStream os(dest,false); root.writeToStream(os);
}
void HappyAccidentAudioProcessor::setStateInformation (const void* data, int size){
    if (auto root = juce::ValueTree::readFromData(data,(size_t)size)){
        if (auto state=root.getChildWithName("PARAMS"); state.isValid()) apvts.replaceState(state);
        userPresets.clear();
        if (auto users=root.getChildWithName("USER_PRESETS"); users.isValid()){
            for (int i=0;i<users.getNumChildren();++i){
                auto p = users.getChild(i); auto nm = p.getProperty("name").toString();
                juce::ValueTree snap("SNAP");
                for (int j=0;j<p.getNumProperties();++j){ auto id=p.getPropertyName(j); if (id!="name") snap.setProperty(id, p.getProperty(id), nullptr); }
                userPresets[nm]=snap;
            }
        }
        auto sa=root.getChildWithName("SNAP_A"); auto sb=root.getChildWithName("SNAP_B");
        if (sa.isValid()) snapA=sa; if (sb.isValid()) snapB=sb;
    }
}

// AB
void HappyAccidentAudioProcessor::storeSnapshotA(){ snapA=capture(); }
void HappyAccidentAudioProcessor::storeSnapshotB(){ snapB=capture(); }
void HappyAccidentAudioProcessor::setMorph (float t){ if (auto* p=apvts.getParameter("morph")) p->setValueNotifyingHost(juce::jlimit(0.0f,1.0f,t)); }

// Editor
juce::AudioProcessorEditor* HappyAccidentAudioProcessor::createEditor(){ return new HappyAccidentAudioProcessorEditor(*this); }
