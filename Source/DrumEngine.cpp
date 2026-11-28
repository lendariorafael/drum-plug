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

                    const auto genre = pattern.genre;
                    switch (lane)
                    {
                        case Lane::Kick:
                        {
                            // Each style has its own kick body, pitch movement and decay.
                            double baseHz = 48.0, sweepHz = 92.0, pitchDecay = 28.0, tail = 10.0;
                            if (genre == Genre::Afrobeats) { baseHz = 48.0; sweepHz = 86.0; pitchDecay = 25.0; tail = 9.5; }
                            if (genre == Genre::Trap)      { baseHz = 43.0; sweepHz = 145.0; pitchDecay = 42.0; tail = 13.5; }
                            if (genre == Genre::RnB)       { baseHz = 52.0; sweepHz = 62.0; pitchDecay = 19.0; tail = 8.0; }
                            if (genre == Genre::Zouk)      { baseHz = 50.0; sweepHz = 76.0; pitchDecay = 23.0; tail = 10.8; }
                            const double phase = 2.0 * pi * (baseHz * t + (sweepHz / pitchDecay) * (1.0 - std::exp(-pitchDecay * t)));
                            const float body = static_cast<float>(std::sin(phase) * std::exp(-tail * t));
                            const float click = (genre == Genre::Trap ? 0.18f : 0.07f) * randomNoise * static_cast<float>(std::exp(-t * 115.0));
                            sample = body + click;
                            break;
                        }
                        case Lane::Snare:
                        {
                            double toneHz = 185.0, decay = 20.0;
                            float noiseMix = 0.72f;
                            if (genre == Genre::Afrobeats) { toneHz = 205.0; decay = 19.0; noiseMix = 0.64f; }
                            if (genre == Genre::Trap)      { toneHz = 190.0; decay = 25.0; noiseMix = 0.88f; }
                            if (genre == Genre::RnB)       { toneHz = 245.0; decay = 17.0; noiseMix = 0.52f; }
                            if (genre == Genre::Zouk)      { toneHz = 225.0; decay = 21.0; noiseMix = 0.58f; }
                            const float tone = static_cast<float>(std::sin(2.0 * pi * toneHz * t));
                            const float snap = randomNoise * static_cast<float>(std::exp(-t * (genre == Genre::Trap ? 72.0 : 58.0)));
                            sample = (noiseMix * snap + (1.0f - noiseMix) * tone) * static_cast<float>(std::exp(-t * decay));
                            break;
                        }
                        case Lane::Hats:
                        {
                            const double decay = genre == Genre::Trap ? 72.0 : (genre == Genre::RnB ? 88.0 : 62.0);
                            const float metallic = 0.72f * randomNoise + 0.18f * static_cast<float>(std::sin(2.0 * pi * 7400.0 * t))
                                                   + 0.10f * static_cast<float>(std::sin(2.0 * pi * 9100.0 * t));
                            sample = metallic * static_cast<float>(std::exp(-t * decay));
                            break;
                        }
                        case Lane::Shaker:
                        {
                            const double decay = genre == Genre::Trap ? 32.0 : (genre == Genre::RnB ? 21.0 : 27.0);
                            const float grain = randomNoise * 0.82f + 0.18f * static_cast<float>(std::sin(2.0 * pi * 5100.0 * t));
                            sample = grain * static_cast<float>(std::exp(-t * decay));
                            break;
                        }
                        case Lane::Percussion:
                        {
                            double toneHz = 720.0, decay = 28.0;
                            float toneMix = 0.42f;
                            if (genre == Genre::Afrobeats) { toneHz = 840.0; decay = 24.0; toneMix = 0.48f; }
                            if (genre == Genre::Trap)      { toneHz = 520.0; decay = 34.0; toneMix = 0.24f; }
                            if (genre == Genre::RnB)       { toneHz = 660.0; decay = 30.0; toneMix = 0.36f; }
                            if (genre == Genre::Zouk)      { toneHz = 1080.0; decay = 23.0; toneMix = 0.68f; }
                            const float wood = static_cast<float>(std::sin(2.0 * pi * toneHz * t));
                            sample = (1.0f - toneMix) * randomNoise + toneMix * wood;
                            sample *= static_cast<float>(std::exp(-t * decay));
                            break;
                        }
                        default: break;
                    }

                    float gain = vel * (lane == Lane::Kick ? 0.82f : 0.42f);
                    if (genre == Genre::Trap && lane == Lane::Kick) gain *= 1.12f;
                    if (genre == Genre::RnB && (lane == Lane::Hats || lane == Lane::Shaker)) gain *= 0.78f;
                    if (genre == Genre::Zouk && lane == Lane::Percussion) gain *= 1.12f;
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
        sequence.addEvent(juce::MidiMessage::noteOff(1, note, static_cast<juce::uint8>(0)), beat + 0.12);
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
