// The laundry room: the machine, what is going round in it, the washing line, and the cat.
#pragma once
#include "Look.h"
#include "PluginProcessor.h"

class LaundryScene : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit LaundryScene (SpinCycleProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    juce::String getTooltip() override;
    void tick (double seconds);          // moves the picture on. The timer calls it, and so do the snapshots

    static void drawGarment (juce::Graphics&, juce::Point<float> at, float size, float angle, const wash::Picture::Thing&, juce::AffineTransform squash = {});
    static void drawIcon (juce::Graphics&, juce::Rectangle<float>, int programme, juce::Colour);
    static juce::Colour dye (int);

    static constexpr float kCx = 276, kCy = 462, kDrum = 150;   // where the drum is, and how many pixels a radius is
    static constexpr int kPanelX = 520, kPanelY = 172;
    enum class Part { none, garment, peg, glass, handle, dial, boot, line, cat };
    std::pair<Part, int> partAt (juce::Point<float>) const;
    wash::Picture now;

private:
    void timerCallback() override;
    void drawRoom (juce::Graphics&) const; void drawLine (juce::Graphics&) const; void drawTop (juce::Graphics&) const; void drawMachine (juce::Graphics&) const; void drawInside (juce::Graphics&) const; void drawThing (juce::Graphics&, const wash::Picture::Thing&, wash::Pocket) const;
    void drawFascia (juce::Graphics&) const; void drawPeg (juce::Graphics&) const; void drawCat (juce::Graphics&) const; void drawBoot (juce::Graphics&) const;
    juce::Point<float> shake() const { return { juce::jlimit (-14.0f, 14.0f, now.shakeX * 110), juce::jlimit (-9.0f, 9.0f, now.shakeY * 70) }; }
    juce::Point<float> onLine (int i) const { const float u = ((float) i + 0.6f) / 8.2f; return { 528 + 540 * u, 62 + 56 * u * (1 - u) }; }
    juce::Point<float> centre() const { return juce::Point<float> (kCx, kCy) + shake(); }
    void set (const char* id, float plain); void toggleDoor();
    juce::String words() const;
    SpinCycleProcessor& proc; double clock = 0, last = 0; float logo = 0, alarm = 0, bootAt = 0, handleAt = 0; std::pair<Part, int> hover { Part::none, 0 }, grab { Part::none, 0 }; juce::RangedAudioParameter* gesture = nullptr; float grabValue = 0; juce::Point<float> grabAt; std::array<float, wash::kLine> dropped {}; std::array<uint32_t, wash::kLine> lineIds {};
};
