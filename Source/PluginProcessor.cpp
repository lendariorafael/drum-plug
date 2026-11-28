#include "PluginProcessor.h"
#include "PluginEditor.h"

DrumPlugAudioProcessor::DrumPlugAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    loopBuffer.setSize(2, 1);
    loopBuffer.clear();
}

void DrumPlugAudioProcessor::prepareToPlay(double sampleRate, int)
{
    const juce::ScopedLock lock(engineLock);
    currentSampleRate = sampleRate;
    loopBuffer = engine.renderLoop(currentSampleRate);
    playhead = 0;
    playing.store(false);
}

void DrumPlugAudioProcessor::releaseResources()
{
    playing.store(false);
}

void DrumPlugAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    midi.clear();

    for (int channel = 0; channel < getTotalNumOutputChannels(); ++channel)
        if (channel < buffer.getNumChannels())
            buffer.clear(channel, 0, buffer.getNumSamples());

    if (!playing.load())
        return;

    const juce::ScopedTryLock lock(engineLock);
    if (!lock.isLocked() || loopBuffer.getNumSamples() <= 1)
        return;

    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        const int source = playhead % loopBuffer.getNumSamples();
        for (int channel = 0; channel < juce::jmin(buffer.getNumChannels(), 2); ++channel)
            buffer.setSample(channel, sample, loopBuffer.getSample(channel, source));
        ++playhead;
    }
}

void DrumPlugAudioProcessor::regenerate()
{
    const juce::ScopedLock lock(engineLock);
    engine.generate();
    loopBuffer = engine.renderLoop(currentSampleRate);
    playhead = 0;
}

void DrumPlugAudioProcessor::startPlayback()
{
    const juce::ScopedLock lock(engineLock);
    if (loopBuffer.getNumSamples() <= 1)
        loopBuffer = engine.renderLoop(currentSampleRate);
    playhead = 0;
    playing.store(true);
}

void DrumPlugAudioProcessor::stopPlayback()
{
    playing.store(false);
    const juce::ScopedLock lock(engineLock);
    playhead = 0;
}

void DrumPlugAudioProcessor::exportMidi()
{
    const juce::ScopedLock lock(engineLock);
    juce::MidiFile midi = engine.createMidiFile();
    auto folder = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("DrumPlugExports");
    folder.createDirectory();
    auto file = folder.getNonexistentChildFile("DrumPlug_Loop", ".mid");
    juce::FileOutputStream stream(file);
    if (stream.openedOk())
        midi.writeTo(stream);
}

void DrumPlugAudioProcessor::exportStems()
{
    const juce::ScopedLock lock(engineLock);
    auto folder = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("DrumPlugExports");
    folder.createDirectory();

    juce::WavAudioFormat wav;
    for (int lane = 0; lane < drumplug::laneCount; ++lane)
    {
        auto audio = engine.renderLoop(currentSampleRate, lane);
        auto file = folder.getNonexistentChildFile("DrumPlug_" + drumplug::DrumEngine::laneName(static_cast<drumplug::Lane>(lane)).replace(" ", "_").replace("/", "_"), ".wav");
        std::unique_ptr<juce::OutputStream> stream(file.createOutputStream());
        if (stream != nullptr)
        {
            auto writer = std::unique_ptr<juce::AudioFormatWriter>(wav.createWriterFor(stream.release(), currentSampleRate, 2, 24, {}, 0));
            if (writer != nullptr)
                writer->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples());
        }
    }
}

juce::AudioProcessorEditor* DrumPlugAudioProcessor::createEditor()
{
    return new DrumPlugAudioProcessorEditor(*this);
}

void DrumPlugAudioProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    juce::ValueTree state("DRUMPLUG");
    const auto p = engine.getPattern();
    state.setProperty("genre", static_cast<int>(p.genre), nullptr);
    state.setProperty("bpm", p.bpm, nullptr);
    for (int lane = 0; lane < drumplug::laneCount; ++lane)
    {
        const auto& row = p.lanes[static_cast<size_t>(lane)];
        state.setProperty("lock" + juce::String(lane), row.locked, nullptr);
        for (int step = 0; step < drumplug::stepCount; ++step)
            state.setProperty("hit" + juce::String(lane) + "_" + juce::String(step), row.velocity[static_cast<size_t>(step)], nullptr);
    }
    juce::MemoryOutputStream stream(destination, false);
    state.writeToStream(stream);
}

void DrumPlugAudioProcessor::setStateInformation(const void* data, int size)
{
    auto state = juce::ValueTree::readFromData(data, static_cast<size_t>(size));
    if (!state.isValid()) return;
    const juce::ScopedLock lock(engineLock);
    engine.setGenre(static_cast<drumplug::Genre>(juce::jlimit(0, 3, static_cast<int>(state.getProperty("genre", 0)))));
    engine.setBpm(static_cast<double>(state.getProperty("bpm", 100.0)));
    for (int lane = 0; lane < drumplug::laneCount; ++lane)
    {
        engine.setLocked(static_cast<drumplug::Lane>(lane), static_cast<bool>(state.getProperty("lock" + juce::String(lane), false)));
        for (int step = 0; step < drumplug::stepCount; ++step)
            engine.setStepVelocity(static_cast<drumplug::Lane>(lane), step, static_cast<float>(state.getProperty("hit" + juce::String(lane) + "_" + juce::String(step), 0.0f)));
    }
    loopBuffer = engine.renderLoop(currentSampleRate);
    playhead = 0;
    playing.store(false);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DrumPlugAudioProcessor();
}
