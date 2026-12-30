// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class FeelLook final : public juce::LookAndFeel_V4 {
public:
    FeelLook();
    void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
};

class FeelEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit FeelEditor(FeelProcessor&);
    ~FeelEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    FeelProcessor& processor;
    FeelLook style;
    std::array<juce::Slider,feel::bands> knobs;
    std::array<std::unique_ptr<FeelProcessor::APVTS::SliderAttachment>,feel::bands> attachments;
    std::array<juce::TextButton,feel::bands> labels;
    juce::ComboBox presets;
    juce::TextButton dry{"A/B : DRY"}, showGraph{"CURVE"}, resetButton{"RESET"};
    juce::Slider output;
    std::unique_ptr<FeelProcessor::APVTS::SliderAttachment> outputAttachment;
    std::unique_ptr<FeelProcessor::APVTS::ButtonAttachment> dryAttachment;
    int selected=2;
    bool graphVisible=true, settingPreset=false;
    void timerCallback() override;
    void selectBand(int);
    void loadPreset(int);
    void drawCurve(juce::Graphics&,juce::Rectangle<float>);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FeelEditor)
};
