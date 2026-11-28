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
    juce::Label brand, subtitle, bpmLabel, genreLabel;
    juce::ComboBox genreBox;
    juce::Slider bpmSlider;
    juce::TextButton generateButton { "GENERATE" }, midiButton { "EXPORT MIDI" }, stemsButton { "EXPORT WAV STEMS" };
    std::array<juce::TextButton, drumplug::laneCount> lockButtons;
    std::array<juce::Label, drumplug::laneCount> laneLabels;
    std::array<std::array<juce::Component, drumplug::stepCount>, drumplug::laneCount> stepCells;

    void refreshPattern();
    void styleButton(juce::TextButton& button, bool primary = false);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DrumPlugAudioProcessorEditor)
};
