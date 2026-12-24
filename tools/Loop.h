// A drum loop with a tune in it, for the tools and tests that need something to wash.
#pragma once
#include <JuceHeader.h>
struct Loop
{
    double rate, bpm; juce::Random dice { 7 }; juce::int64 at = 0;
    void fill (juce::AudioBuffer<float>& b)
    {
        for (int i = 0; i < b.getNumSamples(); ++i, ++at)
        {
            const double pi = juce::MathConstants<double>::pi, beat = (double) at / rate * bpm / 60, sec = 60 / bpm, half = std::fmod (beat, 0.5) * sec, k = std::fmod (beat, 1.0) * sec, s = std::fmod (beat + 1, 2.0) * sec, q = std::fmod (beat, 0.75) * sec;
            const double hz = std::array<double, 4> { 220, 261.6, 329.6, 196 }[(size_t) std::fmod (beat, 4.0)];
            const float n1 = dice.nextFloat() * 2 - 1, n2 = dice.nextFloat() * 2 - 1;
            const float v = (float) (0.7 * std::sin (2 * pi * (50 * k + 4 * (1 - std::exp (-k * 30)))) * std::exp (-k * 9) + 0.4 * n1 * std::exp (-s * 18) + 0.15 * n2 * std::exp (-half * 60) + 0.2 * std::sin (2 * pi * hz * (double) at / rate) * std::exp (-q * 7));
            for (int c = 0; c < b.getNumChannels(); ++c) b.setSample (c, i, v);
        }
    }
};
struct Song : juce::AudioPlayHead   // a host that is playing
{
    double bpm = 120, ppq = 0; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (playing); p.setTimeSignature (TimeSignature { 4, 4 }); return p; }
};
