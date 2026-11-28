#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class DrumPlugAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit DrumPlugAudioProcessorEditor(DrumPlugAudioProcessor&);
    ~DrumPlugAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    DrumPlugAudioProcessor& processor;
    juce::Label brand, subtitle, bpmLabel, genreLabel, tempoValue;
    juce::ComboBox genreBox;
    juce::Slider bpmSlider;
    juce::TextButton startButton { "START" }, stopButton { "STOP" };
    juce::TextButton generateButton { "RE-GENERATE" }, midiButton { "EXPORT MIDI" }, stemsButton { "EXPORT STEMS" };
    std::array<juce::TextButton, drumplug::laneCount> lockButtons;
    std::array<juce::Label, drumplug::laneCount> laneLabels;

    void refreshPattern();
    void styleButton(juce::TextButton& button, juce::Colour fill, juce::Colour text);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DrumPlugAudioProcessorEditor)
};
