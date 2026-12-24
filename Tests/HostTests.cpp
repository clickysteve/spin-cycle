// Opens a built plugin as a host would:  HostTests <path to Spin Cycle.vst3>
#include <JuceHeader.h>
#include "../tools/Loop.h"
static int bad = 0;
static void check (bool ok, const juce::String& what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); bad += ! ok; }
int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI init; if (argc < 2) return 2;
    juce::VST3PluginFormat format; juce::OwnedArray<juce::PluginDescription> found; format.findAllTypesForFile (found, juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]).getFullPathName());
    check (found.size() == 1, "one plugin in the file"); if (found.isEmpty()) return 1;
    std::printf ("      %s %s by %s, %s\n", found[0]->name.toRawUTF8(), found[0]->version.toRawUTF8(), found[0]->manufacturerName.toRawUTF8(), found[0]->category.toRawUTF8()); check (! found[0]->isInstrument, "it is an effect");
    juce::String error; auto p = format.createInstanceFromDescription (*found[0], 48000, 512, error); check (p != nullptr, "opens " + error); if (! p) return 1;
    Song song; Loop loop { 48000, 120 }; p->setPlayHead (&song); p->prepareToPlay (48000, 512); juce::MidiBuffer m; juce::AudioBuffer<float> a (juce::jmax (2, p->getTotalNumInputChannels(), p->getTotalNumOutputChannels()), 512);
    const auto run = [&] (int blocks, bool sound) { float level = 0; for (int i = 0; i < blocks; ++i) { a.clear(); if (sound) loop.fill (a); song.ppq += 512.0 / 24000; p->processBlock (a, m); level = juce::jmax (level, a.getMagnitude (0, 512)); } return level; };
    const float level = run (400, true); check (level > 0.1f && level < 2.2f, "makes a sound"); check (p->getParameters().size() >= 27, juce::String (p->getParameters().size()) + " parameters");
    for (auto* q : p->getParameters()) if (q->getName (40) == "Lock The Door") q->setValueNotifyingHost (1); run (4, true);
    juce::MemoryBlock state; p->getStateInformation (state); auto other = format.createInstanceFromDescription (*found[0], 48000, 512, error); other->setPlayHead (&song); other->prepareToPlay (48000, 512); other->setStateInformation (state.getData(), (int) state.getSize()); std::swap (p, other); check (run (600, false) > 0.01f, "a locked load comes back in another copy"); std::swap (p, other);
    { std::unique_ptr<juce::AudioProcessorEditor> e (p->createEditorIfNeeded()); check (e != nullptr && e->getWidth() == 1080, "has a window"); }
    p->setPlayHead (nullptr); other->setPlayHead (nullptr); other.reset(); p.reset(); std::printf (bad ? "\n%d FAILED\n" : "\nall good\n", bad); return bad ? 1 : 0;
}
