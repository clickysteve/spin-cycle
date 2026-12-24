#pragma once
#include <JuceHeader.h>
#include "Presets.h"
#include "WashEngine.h"

// Where saved presets are kept. The tests point this somewhere else.
struct Shelves { static juce::File& presets(); };

class SpinCycleProcessor : public juce::AudioProcessor
{
public:
    SpinCycleProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 20.0; }

    // Presets live in the plugin's own menu: hosts that restore a "program" on load would otherwise overwrite the saved settings.
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    float value (const char* id) const { return apvts.getRawParameterValue (id)->load (std::memory_order_relaxed); }
    wash::Controls readControls() const;
    void setParameter (const juce::String& id, float plain);
    void loadPreset (int index);
    static bool isButton (const juce::String& id) { return id == "door" || id == "kick"; }   // things you do, not part of a sound

    static constexpr const char* kPresetEnding = ".spincycle";
    static juce::String tidyName (const juce::String&);
    static juce::File presetFile (const juce::String& name) { return Shelves::presets().getChildFile (name + kPresetEnding); }
    static juce::StringArray savedPresets();
    bool savePreset (const juce::String& name);
    bool loadSavedPreset (const juce::String& name);
    juce::String savedPresetName() const { return apvts.state.getProperty ("savedPreset").toString(); }

    void luckyDip (juce::Random&);
    bool goBack();               // to before the last lucky dip, up to 30 times

    juce::AudioProcessorValueTreeState apvts;
    wash::WashEngine engine;

private:
    using Values = std::vector<std::pair<juce::String, float>>;
    Values values() const;
    void apply (const std::function<bool (const juce::String& id, float& plain)>&);
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    bool prepared = false; std::vector<float> spare; wash::Host host; std::vector<Values> before; std::vector<juce::XmlElement> folded;   // the load as last read from a project
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpinCycleProcessor)
};
