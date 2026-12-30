// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "FeelDSP.h"

class FeelProcessor final : public juce::AudioProcessor {
public:
    using APVTS = juce::AudioProcessorValueTreeState;
    inline static constexpr std::array<const char*,feel::bands> ids {"deep","sub","body","presence","air","riser"};
    inline static constexpr std::array<const char*,feel::bands> names {"Deep","Sub","Body","Presence","Air","Air Riser"};
    FeelProcessor();
    void prepareToPlay(double,int) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "FEEL"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Current"; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;
    APVTS parameters;
    std::array<float,feel::bands> gains() const noexcept;
    float trim() const noexcept;
    bool compare() const noexcept;
    double displayRate() const noexcept { return sampleRateForUI.load(); }
    void setParameter(const char*,float);
private:
    static APVTS::ParameterLayout makeLayout();
    std::array<std::atomic<float>*,feel::bands> bandValues{};
    std::atomic<float>* trimValue=nullptr;
    std::atomic<float>* compareValue=nullptr;
    std::atomic<double> sampleRateForUI{48000.};
    feel::Engine engine;
    void render(juce::AudioBuffer<float>&,bool);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FeelProcessor)
};
