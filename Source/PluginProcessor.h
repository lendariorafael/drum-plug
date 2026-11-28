#pragma once
#include <JuceHeader.h>
#include "DrumEngine.h"
#include <atomic>

class DrumPlugAudioProcessor : public juce::AudioProcessor
{
public:
    DrumPlugAudioProcessor();
    ~DrumPlugAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    drumplug::DrumEngine& getEngine() { return engine; }
    void regenerate();
    void startPlayback();
    void stopPlayback();
    bool isPlaying() const { return playing.load(); }
    void exportMidi();
    void exportStems();

private:
    drumplug::DrumEngine engine;
    juce::AudioBuffer<float> loopBuffer;
    double currentSampleRate = 44100.0;
    int playhead = 0;
    std::atomic<bool> playing { false };
    juce::CriticalSection engineLock;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DrumPlugAudioProcessor)
};
