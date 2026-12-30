// SPDX-License-Identifier: AGPL-3.0-only
#include "PluginProcessor.h"
#include "PluginEditor.h"

FeelProcessor::APVTS::ParameterLayout FeelProcessor::makeLayout() {
    APVTS::ParameterLayout layout;
    for(int i=0;i<feel::bands;++i)
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ids[i],1},names[i],
            juce::NormalisableRange<float>{-feel::ranges[i],feel::ranges[i],.1f},0.f,
            juce::AudioParameterFloatAttributes{}.withLabel("dB")));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"trim",1},"Output",juce::NormalisableRange<float>{-18.f,18.f,.1f},0.f,
        juce::AudioParameterFloatAttributes{}.withLabel("dB")));
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"compare",1},"Dry compare",false));
    return layout;
}
FeelProcessor::FeelProcessor()
    : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
                                      .withOutput("Output",juce::AudioChannelSet::stereo(),true)),
      parameters(*this,nullptr,"FEELState",makeLayout()) {
    for(int i=0;i<feel::bands;++i) bandValues[i]=parameters.getRawParameterValue(ids[i]);
    trimValue=parameters.getRawParameterValue("trim");
    compareValue=parameters.getRawParameterValue("compare");
}
std::array<float,feel::bands> FeelProcessor::gains() const noexcept {
    std::array<float,feel::bands> out{};
    for(int i=0;i<feel::bands;++i) out[i]=bandValues[i]->load(std::memory_order_relaxed);
    return out;
}
float FeelProcessor::trim() const noexcept { return trimValue->load(std::memory_order_relaxed); }
bool FeelProcessor::compare() const noexcept { return compareValue->load(std::memory_order_relaxed)>.5f; }
void FeelProcessor::prepareToPlay(double sr,int) {
    sampleRateForUI.store(sr); engine.prepare(sr,gains(),trim(),compare());
}
void FeelProcessor::reset() { engine.prepare(displayRate(),gains(),trim(),compare()); }
bool FeelProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    const auto out=l.getMainOutputChannelSet();
    return (out==juce::AudioChannelSet::mono()||out==juce::AudioChannelSet::stereo())
        && out==l.getMainInputChannelSet();
}
void FeelProcessor::render(juce::AudioBuffer<float>& buffer,bool hostBypass) {
    juce::ScopedNoDenormals noDenormals;
    const int chans=juce::jmin(buffer.getNumChannels(),getTotalNumInputChannels(),2);
    for(int ch=chans;ch<buffer.getNumChannels();++ch) buffer.clear(ch,0,buffer.getNumSamples());
    if(chans<1) return;
    engine.targets(gains(),trim(),compare()||hostBypass);
    auto* a=buffer.getWritePointer(0);
    auto* b=chans>1?buffer.getWritePointer(1):nullptr;
    for(int n=0;n<buffer.getNumSamples();++n) {
        engine.advance();
        a[n]=engine.tick(0,a[n]);
        if(b) b[n]=engine.tick(1,b[n]);
    }
}
void FeelProcessor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&) { render(b,false); }
void FeelProcessor::processBlockBypassed(juce::AudioBuffer<float>& b,juce::MidiBuffer&) {
    // Host bypass must be exactly dry; keep filter states advancing for a smooth return.
    juce::ScopedNoDenormals noDenormals;
    const int ch=juce::jmin(b.getNumChannels(),getTotalNumInputChannels(),2);
    engine.targets(gains(),trim(),true);
    for(int n=0;n<b.getNumSamples();++n) {
        engine.advance(); for(int c=0;c<ch;++c) (void)engine.tick(c,b.getReadPointer(c)[n]);
    }
    for(int c=ch;c<b.getNumChannels();++c) b.clear(c,0,b.getNumSamples());
}
void FeelProcessor::setParameter(const char* id,float v) {
    if(auto* p=parameters.getParameter(id)) {
        p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(v)); p->endChangeGesture();
    }
}
void FeelProcessor::getStateInformation(juce::MemoryBlock& block) {
    if(auto xml=parameters.copyState().createXml()) copyXmlToBinary(*xml,block);
}
void FeelProcessor::setStateInformation(const void* data,int bytes) {
    if(auto xml=getXmlFromBinary(data,bytes); xml&&xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessorEditor* FeelProcessor::createEditor(){return new FeelEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new FeelProcessor();}
