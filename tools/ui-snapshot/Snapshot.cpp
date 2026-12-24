// Draws the real editor to PNGs without a window, with a drum loop going round in it:  Snapshot <folder> [preset[:seconds] ...]
#include "PluginEditor.h"
#include "../Loop.h"
int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI init;
    const juce::File dir (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : ".")); dir.createDirectory();
    juce::StringArray list; for (int i = 2; i < argc; ++i) list.add (argv[i]); if (list.isEmpty()) list.add ("0");
    for (const auto& what : list)
    {
        const int which = what.getIntValue(); const double secs = what.contains (":") ? what.fromFirstOccurrenceOf (":", false, false).getDoubleValue() : 8.0;
        SpinCycleProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.loadPreset (which); p.prepareToPlay (48000, 512); Song song; p.setPlayHead (&song);
        SpinCycleEditor e (p); Loop loop { 48000, 120 }; juce::MidiBuffer m; juce::AudioBuffer<float> a (2, 512);
        for (int i = 0; i < (int) (secs * 48000 / 512); ++i) { song.ppq = i * 512.0 / 48000 * 2; loop.fill (a); p.processBlock (a, m); if (i % 2 == 0) e.room.scene.tick (1024.0 / 48000); }
        const auto img = e.createComponentSnapshot (e.getLocalBounds(), true, 1.5f);
        const auto f = dir.getChildFile ("ui" + juce::String (which) + ".png"); f.deleteFile(); juce::FileOutputStream out (f); juce::PNGImageFormat().writeImageToStream (img, out); p.setPlayHead (nullptr);
    }
    return 0;
}
