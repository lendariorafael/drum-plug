#pragma once
#include <JuceHeader.h>
#include <array>
#include <random>

namespace drumplug
{
    enum class Genre { Afrobeats = 0, Trap, RnB, Zouk };
    enum class Lane  { Kick = 0, Snare, Hats, Percussion, Shaker, Count };

    constexpr int stepCount = 16;
    constexpr int laneCount = static_cast<int>(Lane::Count);

    struct LanePattern
    {
        std::array<float, stepCount> velocity{};
        bool locked = false;
    };

    struct Pattern
    {
        std::array<LanePattern, laneCount> lanes;
        Genre genre = Genre::Afrobeats;
        double bpm = 100.0;
    };

    class DrumEngine
    {
    public:
        DrumEngine();

        Pattern getPattern() const;
        void setGenre(Genre genre);
        void setBpm(double bpm);
        void setLocked(Lane lane, bool locked);
        void setStepVelocity(Lane lane, int step, float velocity);
        void generate();

        juce::AudioBuffer<float> renderLoop(double sampleRate, int laneToRender = -1) const;
        juce::MidiFile createMidiFile() const;
        static juce::String genreName(Genre genre);
        static juce::String laneName(Lane lane);

    private:
        Pattern pattern;
        std::mt19937 random { std::random_device{}() };

        bool chance(float probability);
        float velocity(float minimum = 0.62f, float maximum = 0.98f);
        void generateLane(Lane lane);
        void addHit(juce::MidiMessageSequence& sequence, int note, double beat, float vel) const;
    };
}
