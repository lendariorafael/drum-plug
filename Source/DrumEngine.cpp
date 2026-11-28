#include "DrumEngine.h"
#include <cmath>
#include <algorithm>

namespace drumplug
{
    namespace
    {
        constexpr double pi = 3.14159265358979323846;
        constexpr int midiNotes[laneCount] = { 36, 38, 42, 75, 70 };
    }

    DrumEngine::DrumEngine()
    {
        generate();
    }

    Pattern DrumEngine::getPattern() const { return pattern; }
    void DrumEngine::setGenre(Genre genre) { pattern.genre = genre; }
    void DrumEngine::setBpm(double bpm) { pattern.bpm = juce::jlimit(50.0, 200.0, bpm); }

    void DrumEngine::setLocked(Lane lane, bool locked)
    {
        pattern.lanes[static_cast<int>(lane)].locked = locked;
    }

    void DrumEngine::setStepVelocity(Lane lane, int step, float value)
    {
        if (step >= 0 && step < stepCount)
            pattern.lanes[static_cast<int>(lane)].velocity[static_cast<size_t>(step)] = juce::jlimit(0.0f, 1.0f, value);
    }

    bool DrumEngine::chance(float probability)
    {
        return std::uniform_real_distribution<float>(0.0f, 1.0f)(random) < probability;
    }

    float DrumEngine::velocity(float minimum, float maximum)
    {
        return std::uniform_real_distribution<float>(minimum, maximum)(random);
    }

    void DrumEngine::generate()
    {
        for (int i = 0; i < laneCount; ++i)
            generateLane(static_cast<Lane>(i));
    }

    void DrumEngine::generateLane(Lane lane)
    {
        auto& hits = pattern.lanes[static_cast<int>(lane)].velocity;
        if (pattern.lanes[static_cast<int>(lane)].locked)
            return;

        hits.fill(0.0f);
        const auto g = pattern.genre;

        for (int s = 0; s < stepCount; ++s)
        {
            const bool beat = (s % 4) == 0;
            const bool offbeat = (s % 4) == 2;
            float p = 0.0f;

            switch (lane)
            {
                case Lane::Kick:
                    if (g == Genre::Afrobeats) p = beat ? 0.88f : (offbeat ? 0.36f : 0.13f);
                    if (g == Genre::Trap)      p = beat ? 0.94f : (s == 10 ? 0.65f : 0.12f);
                    if (g == Genre::RnB)       p = beat ? 0.82f : (offbeat ? 0.25f : 0.08f);
                    if (g == Genre::Zouk)      p = beat ? 0.91f : (offbeat ? 0.46f : 0.10f);
                    break;

                case Lane::Snare:
                    if (g == Genre::Trap) p = (s == 4 || s == 12) ? 0.98f : (s == 15 ? 0.12f : 0.0f);
                    else if (g == Genre::RnB) p = (s == 4 || s == 12) ? 0.88f : (s == 14 ? 0.18f : 0.0f);
                    else p = (s == 4 || s == 12) ? 0.91f : (s == 7 || s == 15 ? 0.13f : 0.0f);
                    break;

                case Lane::Hats:
                    if (g == Genre::Trap) p = (s % 2 == 0) ? 0.95f : 0.72f;
                    else if (g == Genre::RnB) p = (s % 2 == 0) ? 0.72f : 0.18f;
                    else p = (s % 2 == 0) ? 0.78f : 0.38f;
                    if (g == Genre::Trap && s % 4 == 3) p = 0.82f;
                    break;

                case Lane::Percussion:
                    if (g == Genre::Afrobeats) p = (s % 4 == 1 || s % 4 == 3) ? 0.80f : 0.24f;
                    if (g == Genre::Trap)      p = (s == 6 || s == 14) ? 0.30f : 0.05f;
                    if (g == Genre::RnB)       p = (s == 3 || s == 7 || s == 11 || s == 15) ? 0.48f : 0.08f;
                    if (g == Genre::Zouk)      p = (s % 4 == 1 || s % 4 == 2 || s % 4 == 3) ? 0.86f : 0.20f;
                    break;

                case Lane::Shaker:
                    if (g == Genre::Afrobeats || g == Genre::Zouk) p = (s % 2 == 1) ? 0.72f : 0.18f;
                    else if (g == Genre::RnB) p = (s % 4 == 2) ? 0.38f : 0.06f;
                    else p = (s % 4 == 3) ? 0.20f : 0.0f;
                    break;

                default: break;
            }

            if (chance(p))
            {
                const float accent = (s % 4 == 0) ? 1.0f : 0.82f;
                hits[static_cast<size_t>(s)] = velocity(0.58f, 0.98f) * accent;
            }
        }

        if (lane == Lane::Kick && std::none_of(hits.begin(), hits.end(), [](float v) { return v > 0.0f; }))
            hits[0] = 0.9f;
    }

    juce::String DrumEngine::genreName(Genre genre)
    {
        switch (genre)
        {
            case Genre::Afrobeats: return "Afrobeats";
            case Genre::Trap: return "Trap";
            case Genre::RnB: return "R&B";
            case Genre::Zouk: return "Zouk";
        }
        return "Afrobeats";
    }

    juce::String DrumEngine::laneName(Lane lane)
    {
        switch (lane)
        {
            case Lane::Kick: return "KICK";
            case Lane::Snare: return "SNARE / CLAP";
            case Lane::Hats: return "HI-HATS";
            case Lane::Percussion: return "PERCUSSION";
            case Lane::Shaker: return "SHAKER";
            default: return {};
        }
    }

    juce::AudioBuffer<float> DrumEngine::renderLoop(double sampleRate, int laneToRender) const
    {
        const double safeRate = juce::jmax(22050.0, sampleRate);
        const double duration = 60.0 / pattern.bpm * 4.0;
        const int totalSamples = juce::jmax(1, static_cast<int>(std::ceil(duration * safeRate)));
        juce::AudioBuffer<float> output(2, totalSamples);
        output.clear();

        std::mt19937 noiseRandom(0x4452554d);
        std::uniform_real_distribution<float> noise(-1.0f, 1.0f);

        for (int laneIndex = 0; laneIndex < laneCount; ++laneIndex)
        {
            if (laneToRender >= 0 && laneToRender != laneIndex)
                continue;

            const auto lane = static_cast<Lane>(laneIndex);
            const auto& row = pattern.lanes[static_cast<size_t>(laneIndex)];
            for (int step = 0; step < stepCount; ++step)
            {
                const float vel = row.velocity[static_cast<size_t>(step)];
                if (vel <= 0.001f) continue;

                const int start = static_cast<int>(std::round((duration * step / stepCount) * safeRate));
                const int length = juce::jmin(totalSamples - start, static_cast<int>(safeRate * 0.42));
                if (length <= 0) continue;

                for (int n = 0; n < length; ++n)
                {
                    const double t = static_cast<double>(n) / safeRate;
                    float sample = 0.0f;
                    const float randomNoise = noise(noiseRandom);

                    switch (lane)
                    {
                        case Lane::Kick:
                        {
                            const double frequency = 42.0 + 105.0 * std::exp(-t * 32.0);
                            const double phase = 2.0 * pi * (42.0 * t + (105.0 / 32.0) * (1.0 - std::exp(-32.0 * t)));
                            sample = static_cast<float>(std::sin(phase) * std::exp(-t * 10.5));
                            break;
                        }
                        case Lane::Snare:
                            sample = (0.72f * randomNoise + 0.28f * std::sin(2.0 * pi * 185.0 * t))
                                     * static_cast<float>(std::exp(-t * 20.0));
                            break;
                        case Lane::Hats:
                        case Lane::Shaker:
                            sample = randomNoise * static_cast<float>(std::exp(-t * (lane == Lane::Hats ? 55.0 : 24.0)));
                            break;
                        case Lane::Percussion:
                            sample = (0.58f * randomNoise + 0.42f * std::sin(2.0 * pi * 720.0 * t))
                                     * static_cast<float>(std::exp(-t * 28.0));
                            break;
                        default: break;
                    }

                    const float gain = vel * (lane == Lane::Kick ? 0.82f : 0.42f);
                    const float value = sample * gain;
                    const int pos = start + n;
                    output.addSample(0, pos, value);
                    output.addSample(1, pos, value);
                }
            }
        }

        for (int channel = 0; channel < output.getNumChannels(); ++channel)
            juce::FloatVectorOperations::clip(output.getWritePointer(channel), output.getReadPointer(channel), -0.98f, 0.98f, totalSamples);

        return output;
    }

    void DrumEngine::addHit(juce::MidiMessageSequence& sequence, int note, double beat, float vel) const
    {
        sequence.addEvent(juce::MidiMessage::noteOn(1, note, static_cast<juce::uint8>(juce::jlimit(1, 127, static_cast<int>(vel * 127.0f)))), beat);
        sequence.addEvent(juce::MidiMessage::noteOff(1, note, 0), beat + 0.12);
    }

    juce::MidiFile DrumEngine::createMidiFile() const
    {
        juce::MidiFile file;
        file.setTicksPerQuarterNote(960);
        juce::MidiMessageSequence tempo;
        tempo.addEvent(juce::MidiMessage::tempoMetaEvent(static_cast<int>(60000000.0 / pattern.bpm)), 0.0);
        file.addTrack(tempo);

        for (int lane = 0; lane < laneCount; ++lane)
        {
            juce::MidiMessageSequence sequence;
            for (int step = 0; step < stepCount; ++step)
            {
                const float vel = pattern.lanes[static_cast<size_t>(lane)].velocity[static_cast<size_t>(step)];
                if (vel > 0.001f)
                    addHit(sequence, midiNotes[lane], (static_cast<double>(step) / 4.0) * (60.0 / pattern.bpm), vel);
            }
            sequence.updateMatchedPairs();
            file.addTrack(sequence);
        }
        return file;
    }
}
