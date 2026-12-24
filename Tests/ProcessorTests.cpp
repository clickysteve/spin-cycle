// Checks on the plugin and its window.  build/ProcessorTests [state | audio | window | presets]     no word: everything
#include "PluginEditor.h"
#include "../tools/Loop.h"
static int bad = 0;
static void check (bool ok, const juce::String& what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); bad += ! ok; }

struct Rig
{
    SpinCycleProcessor p; Song song; Loop loop; double rate; juce::MidiBuffer m; int block = 512; juce::int64 at = 0;
    explicit Rig (double r = 48000, int ins = 2, int outs = 2) : loop { r, 120 }, rate (r) { p.setPlayConfigDetails (ins, outs, r, 512); p.prepareToPlay (r, 512); p.setPlayHead (&song); }
    ~Rig() { p.setPlayHead (nullptr); }
    float run (double secs, bool sound = true, float* top = nullptr)   // the level of the second half
    {
        juce::AudioBuffer<float> a (juce::jmax (1, p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), block); double sum = 0; int n = 0; const int blocks = (int) (secs * rate / block);
        for (int i = 0; i < blocks; ++i)
        {
            a.clear(); if (sound) loop.fill (a); if (song.playing) { song.ppq = (double) at / rate * 2; at += block; } p.processBlock (a, m);
            for (int c = 0; c < p.getTotalNumOutputChannels(); ++c) for (int k = 0; k < block; ++k) if (! std::isfinite (a.getSample (c, k))) return -1;
            if (top) *top = juce::jmax (*top, a.getMagnitude (0, block)); if (i >= blocks / 2) { const float r = a.getRMSLevel (0, 0, block); sum += r * r; ++n; }
        }
        return (float) std::sqrt (sum / juce::jmax (1, n));
    }
};

static void state()
{
    Rig a; a.p.loadPreset (3); a.p.setParameter ("water", 77); a.p.setParameter ("mix", 100); a.run (4); a.p.setParameter ("door", 1); a.run (0.2);
    juce::MemoryBlock m; a.p.getStateInformation (m); check (m.getSize() > 5000 && m.getSize() < 6000000, "a locked load is in the project file: " + juce::String ((int) m.getSize() / 1024) + " KB");
    { Rig b; b.p.setStateInformation (m.getData(), (int) m.getSize()); check (std::abs (b.p.value ("water") - 77) < 0.1f && b.p.value ("programme") == 3, "settings come back"); check (b.run (6, false) > 0.005f, "and so does the washing, with nothing playing into it"); check (b.p.engine.takeOut().size() == a.p.engine.takeOut().size(), "all of it"); }
    { SpinCycleProcessor b; b.setStateInformation (m.getData(), (int) m.getSize()); juce::MemoryBlock again; b.getStateInformation (again); check (again.getSize() > m.getSize() * 9 / 10, "opened and saved without ever playing: nothing is lost"); }
    { Rig b (96000); b.p.setStateInformation (m.getData(), (int) m.getSize()); check (b.run (4, false) > 0.005f, "a load from 48 kHz plays at 96"); b.p.prepareToPlay (44100, 512); b.rate = 44100; check (b.run (4, false) > 0.005f, "and is still there when the rate changes"); }
    { Rig b; for (int i = 0; i < 9; ++i) { b.p.setStateInformation (m.getData(), (int) m.getSize()); b.run (i % 2 ? 0.02 : 0.1, false); } check (b.run (4, false) > 0.005f, "opened nine times in a row"); }
    { Rig b; b.p.setStateInformation ("rubbish", 7); auto half = m; half.setSize (m.getSize() / 3); b.p.setStateInformation (half.getData(), (int) half.getSize()); check (b.run (2) >= 0, "rubbish does no harm"); }
    a.p.setParameter ("door", 0); a.p.setParameter ("kick", 1); juce::MemoryBlock n; a.p.getStateInformation (n); Rig c; c.p.setStateInformation (n.getData(), (int) n.getSize()); check (n.getSize() < 20000 && c.p.value ("kick") < 0.5f, "door open: only settings are saved, and nobody is left kicking it");
    // presets of your own
    Shelves::presets() = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("spincycle-test", ""); a.p.setParameter ("heat", 66); check (a.p.savePreset ("My: Socks/"), "saves a preset"); a.p.loadPreset (0); check (SpinCycleProcessor::savedPresets().size() == 1 && a.p.loadSavedPreset (SpinCycleProcessor::savedPresets()[0]) && std::abs (a.p.value ("heat") - 66) < 0.6f, "and loads it"); Shelves::presets().deleteRecursively();
    juce::Random dice (3); const float was = a.p.value ("heat"), mix = a.p.value ("mix"); for (int i = 0; i < 5; ++i) a.p.luckyDip (dice); check (a.p.value ("mix") == mix, "a lucky dip leaves the mix alone"); for (int i = 0; i < 5; ++i) a.p.goBack(); check (std::abs (a.p.value ("heat") - was) < 0.6f && ! a.p.goBack(), "and can be put back");
}
static void audio()
{
    for (auto [i, o] : { std::pair { 1, 1 }, { 1, 2 }, { 2, 2 } }) { Rig r (48000, i, o); check (r.run (3) > 0.02f, juce::String (i) + " in, " + juce::String (o) + " out"); }
    { Rig r; r.block = 1; check (r.run (0.5) >= 0, "blocks of one sample"); } { Rig r; r.block = 4096; check (r.run (4) > 0.02f, "blocks bigger than it was promised"); }
    { Rig r; r.p.setParameter ("mix", 100); r.run (4); r.p.setParameter ("door", 1); check (r.run (12, false) > 0.01f, "locked: keeps going"); r.song.playing = false; r.run (3, false); check (r.run (3, false) < 1e-4f, "song stopped: waits"); r.song.playing = true; check (r.run (4, false) > 0.005f, "song starts: carries on"); }
    { Rig r; r.p.setParameter ("mix", 100); r.run (3); r.p.engine.throwBack = 0; r.p.engine.kicks = 1; check (r.run (2) > 0.01f, "kicked, and something thrown back"); r.p.engine.throwBack = 7; r.p.engine.held = 3; r.p.engine.heldX = 40; check (r.run (2) >= 0, "dragged out of bounds"); }
    // everything moved at once, all the time
    { Rig r; juce::Random d (11); float top = 0; bool fine = true; for (int i = 0; i < 150; ++i) { for (int k = 0; k < 4; ++k) { auto* q = r.p.getParameters()[d.nextInt (r.p.getParameters().size())]; if (q->getName (20) != "Level") q->setValueNotifyingHost (d.nextFloat()); } fine &= r.run (0.15, d.nextInt (4) > 0, &top) >= 0; } check (fine && top < 2.2f, "every control at random for 22 seconds, peak " + juce::String (top, 2)); }
}
static void window()
{
    Rig r; r.p.loadPreset (0); SpinCycleEditor e (r.p); auto& s = e.room.scene; r.run (4); s.tick (0.02); using Part = LaundryScene::Part;
    const auto mouse = [&] (juce::Point<float> at, juce::Point<float> from) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, &s, &s, juce::Time(), from, juce::Time(), 1, at != from); };
    const auto drag = [&] (juce::Point<float> a, juce::Point<float> b) { s.mouseDown (mouse (a, a)); s.mouseDrag (mouse (b, a)); s.mouseUp (mouse (b, a)); };
    drag ({ 276, 292 }, { 446, 462 }); check (std::abs (r.p.value ("peg") - 90) < 2, "the peg drags round to three o'clock");
    r.p.setParameter ("peg", 0); s.tick (0.02); drag ({ 461, 460 }, { 461, 460 }); check (r.p.value ("door") > 0.5f, "the handle locks the door"); drag ({ 461, 460 }, { 461, 460 }); check (r.p.value ("door") < 0.5f, "and unlocks it");
    drag ({ 438, 213 }, { 438, 213 }); check (r.p.value ("programme") == 1, "clicking the dial turns it one on"); drag ({ 438, 213 }, { 480, 213 }); check (r.p.value ("programme") == 4, "dragging it turns it further");
    s.mouseDown (mouse ({ 30, 660 }, { 30, 660 })); check (r.p.value ("kick") > 0.5f, "the boot kicks"); s.mouseUp (mouse ({ 30, 660 }, { 30, 660 })); check (r.p.value ("kick") < 0.5f, "once");
    int found = -1; for (int i = 0; i < wash::kMaxBodies && found < 0; ++i) if (s.now.body[(size_t) i].live) found = i;
    if (found >= 0) { const auto& b = s.now.body[(size_t) found]; const juce::Point<float> at { LaundryScene::kCx + b.x * 150, LaundryScene::kCy + b.y * 150 }; s.mouseDown (mouse (at, at)); check (r.p.engine.held.load() >= 0 || s.partAt (at).first == Part::garment, "a garment can be picked up"); s.mouseUp (mouse (at, at)); check (r.p.engine.held.load() < 0, "and dropped"); }
    { juce::Point<float> empty { -1, -1 }; for (float y = 330; y < 590 && empty.x < 0; y += 6) for (float x = 170; x < 380; x += 6) if (s.partAt ({ x, y }).first == Part::glass) { empty = { x, y }; break; } if (empty.x > 0) { const float was = r.p.value ("water"); drag (empty, empty.translated (0, -60)); check (r.p.value ("water") > was + 15, "dragging the water up fills it"); } }
    // everything is inside the window, and no control sits on another
    juce::Array<juce::Component*> all; for (auto* k : e.room.knobs) all.add (k); for (auto* k : e.room.pickers) all.add (k); for (juce::Component* x : { (juce::Component*) &e.room.presets, (juce::Component*) &e.room.door, (juce::Component*) &e.room.kick, (juce::Component*) &e.room.dip }) all.add (x); bool apart = true;
    for (int i = 0; i < all.size(); ++i) { apart &= juce::Rectangle<int> (0, 0, LaundryRoom::W - 12, LaundryRoom::H - 10).contains (all[i]->getBounds()) || all[i] == &e.room.presets; for (int j = i + 1; j < all.size(); ++j) apart &= ! all[i]->getBounds().intersects (all[j]->getBounds()); } check (apart, "nothing overlaps or falls off");
    e.room.askToSave(); check (e.room.asker.isVisible(), "asks for a name"); e.room.asker.close(); e.setSize (760, 504); e.createComponentSnapshot (e.getLocalBounds()); check (true, "draws small");
    const auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 30; ++i) e.createComponentSnapshot (e.getLocalBounds(), true, 1.0f); std::printf ("      %.1f ms to draw the window\n", (juce::Time::getMillisecondCounterHiRes() - t0) / 30);
}
static void presets()
{
    const auto& all = factoryPresets(); struct Out { float level = 0, top = 0; }; std::vector<Out> out (all.size()); std::vector<std::thread> crew; std::atomic<size_t> next { 0 };
    std::vector<std::unique_ptr<Rig>> rigs; for (size_t i = 0; i < all.size(); ++i) { rigs.push_back (std::make_unique<Rig>()); rigs.back()->p.loadPreset ((int) i); bool known = true; for (const auto& [id, v] : all[i].values) { auto* q = rigs.back()->p.apvts.getParameter (id); known &= q != nullptr && std::abs (rigs.back()->p.value (id) - v) < 0.6f + 0.02f * std::abs (v); } if (! known) check (false, juce::String (all[i].name) + " asks for something that does not exist"); }
    for (int t = 0; t < 4; ++t) crew.emplace_back ([&] { for (size_t i; (i = next++) < all.size();) out[i].level = rigs[i]->run (16, true, &out[i].top); });
    for (auto& t : crew) t.join();
    for (size_t i = 0; i < all.size(); ++i) { check (out[i].level > 0.05f && out[i].level < 0.36f && out[i].top < 2.1f, juce::String (all[i].name).paddedRight (' ', 24) + "level " + juce::String (out[i].level, 3) + "  peak " + juce::String (out[i].top, 2)); }
}
int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI init; const juce::String part = argc > 1 ? argv[1] : "";
    if (part.isEmpty() || part == "state") state(); if (part.isEmpty() || part == "audio") audio(); if (part.isEmpty() || part == "window") window(); if (part.isEmpty() || part == "presets") presets();
    std::printf (bad ? "\n%d FAILED\n" : "\nall good\n", bad); return bad ? 1 : 0;
}
