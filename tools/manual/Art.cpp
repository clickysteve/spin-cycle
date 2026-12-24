// Draws the manual's pictures from the plugin itself, and writes down what is on it:  Art <folder> <list>
// Each line of the list:  name  scale  x,y,w,h  setting=value ...     a piece of the window, in window units (1080 x 716)
//                         name  scale  logo | icon=n | thing=n | cat=0-2 | garment=kind,colour[,stain[,life[,size[,insideout]]]]     by itself, on nothing
//                         name  scale  machine  setting=value ...      the machine, with nothing behind it
//                         data                                         the parameters, programmes, presets and tooltips, as data.json
// Settings are parameter names. Also: preset=n (goes first), secs=n (how long it has been going), quiet=1 (nothing to wash).
#include "PluginProcessor.h"
#define private public   // the pictures of the cat and so on belong to the scene
#include "LaundryScene.h"
#undef private
#include "PluginEditor.h"
#include "../Loop.h"

static void write (const juce::Image& img, const juce::File& f) { f.deleteFile(); juce::FileOutputStream out (f); juce::PNGImageFormat().writeImageToStream (img, out); }
static juce::var object (std::initializer_list<std::pair<const char*, juce::var>> l) { auto* o = new juce::DynamicObject(); for (const auto& [k, v] : l) o->setProperty (k, v); return juce::var (o); }

static void writeData (const juce::File& f)
{
    SpinCycleProcessor p; SpinCycleEditor e (p); juce::Array<juce::var> params, progs, presets; juce::StringPairArray labels, tips;
    for (auto* c : e.room.getChildren())
    {
        if (auto* k = dynamic_cast<Knob*> (c)) tips.set (k->getComponentID(), k->slider.getTooltip() + "\n" + k->slider.getTitle());
        if (auto* k = dynamic_cast<Picker*> (c)) tips.set ("#" + juce::String (e.room.pickers.indexOf (k)), k->box.getTooltip() + "\n" + k->box.getTitle());
    }
    const juce::StringArray pickerIds { "chop", "turn", "ironTo", "cycle", "pocket" };
    for (auto* q : p.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q))
        {
            const auto range = r->getNormalisableRange(); const int at = pickerIds.indexOf (r->paramID); const auto tip = at >= 0 ? tips["#" + juce::String (at)] : tips[r->paramID];
            juce::Array<juce::var> choices; if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (r)) for (const auto& s : c->choices) choices.add (s);
            params.add (object ({ { "id", r->paramID }, { "name", r->getName (99) }, { "min", range.start }, { "max", range.end }, { "step", range.interval }, { "default", r->convertFrom0to1 (r->getDefaultValue()) }, { "choices", choices }, { "tip", tip.upToFirstOccurrenceOf ("\n", false, false) } }));
        }
    for (const auto& g : wash::programmes()) progs.add (object ({ { "name", g.name }, { "blurb", g.blurb } }));
    for (const auto& s : factoryPresets()) { auto* v = new juce::DynamicObject(); for (const auto& [id, x] : s.values) v->setProperty (id, x); presets.add (object ({ { "name", s.name }, { "values", juce::var (v) } })); }
    f.replaceWithText (juce::JSON::toString (object ({ { "version", SC_VERSION_LABEL }, { "params", params }, { "programmes", progs }, { "presets", presets } }), true, 6));
}

int main (int argc, char** argv)
{
    if (argc < 3) { std::puts ("Art <folder> <list>"); return 1; }
    const juce::ScopedJuceInitialiser_GUI init; const auto here = juce::File::getCurrentWorkingDirectory(); const auto dir = here.getChildFile (argv[1]); dir.createDirectory();
    const auto temp = juce::File::createTempFile ("spincycle"); temp.createDirectory(); Shelves::presets() = temp;   // not the owner's presets
    int bad = 0; juce::StringArray lines; here.getChildFile (argv[2]).readLines (lines);
    for (const auto& line : lines)
    {
        auto w = juce::StringArray::fromTokens (line, " ", ""); w.removeEmptyStrings(); if (w.isEmpty() || w[0].startsWith ("#")) continue;
        if (w[0] == "data") { writeData (dir.getChildFile ("data.json")); continue; }
        if (w.size() < 3) continue;
        const auto f = dir.getChildFile (w[0] + ".png"); const float scale = w[1].getFloatValue(); const auto kind = w[2].upToFirstOccurrenceOf ("=", false, false);
        if (juce::StringArray { "logo", "icon", "thing", "garment", "cat" }.contains (kind))
        {
            const auto of = juce::StringArray::fromTokens (w[2].fromFirstOccurrenceOf ("=", false, false), ",", ""); const auto n = [&] (int i, float d) { return i < of.size() ? of[i].getFloatValue() : d; };
            const auto size = kind == "logo" ? juce::Point<float> (416, 76) : kind == "cat" ? juce::Point<float> (150, 122) : kind == "icon" ? juce::Point<float> (48, 48) : juce::Point<float> (72, 72);
            juce::Image img (juce::Image::ARGB, juce::roundToInt (size.x * scale), juce::roundToInt (size.y * scale), true); juce::Graphics g (img); g.addTransform (juce::AffineTransform::scale (scale));
            if (kind == "logo") look::drawLogo (g, { 14, 14, 390, 47 }, 0);
            else if (kind == "icon") LaundryScene::drawIcon (g, { 2, 2, 44, 44 }, (int) n (0, 0), of.size() > 1 ? look::cream : look::ink);
            else if (kind == "garment") { wash::Picture::Thing t; t.kind = (int) n (0, 0); t.colour = (int) n (1, 0); t.stain = (int) n (2, -1); t.life = n (3, 1); t.size = n (4, 0); t.insideOut = n (5, 0) > 0; LaundryScene::drawGarment (g, { 36, 36 }, 32 * (1 + 0.12f * t.size), 0, t); }
            else
            {
                SpinCycleProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512); LaundryScene s (p); s.now = {}; s.clock = 0.55;
                if (kind == "cat") { s.alarm = n (0, 0) > 1 ? 1.0f : 0.0f; s.now.rpm = n (0, 0) > 0 ? 100.0f : 0.0f; s.now.angle = 0.9f; g.addTransform (juce::AffineTransform::translation (-418 + 76, -171 + 82)); s.drawCat (g); }
                else { wash::Picture::Thing t; t.r = 0.165f; const auto which = (wash::Pocket) (int) n (0, 1); t.angle = which == wash::Pocket::change ? 0.0f : -0.3f; if (which == wash::Pocket::keys) t.r = 0.17f; g.addTransform (juce::AffineTransform::translation (36, 36)); s.drawThing (g, t, which); }
            }
            write (img, f); continue;
        }
        SpinCycleProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); double secs = 6; bool quiet = false;
        for (int i = 3; i < w.size(); ++i)
        {
            const auto id = w[i].upToFirstOccurrenceOf ("=", false, false), v = w[i].fromFirstOccurrenceOf ("=", false, false);
            if (id == "preset") p.loadPreset (v.getIntValue()); else if (id == "secs") secs = v.getDoubleValue(); else if (id == "quiet") quiet = true;
            else if (p.apvts.getParameter (id) != nullptr) p.setParameter (id, v.getFloatValue()); else { std::printf ("%s: no setting called %s\n", w[0].toRawUTF8(), id.toRawUTF8()); ++bad; }
        }
        p.prepareToPlay (48000, 512); Song song; p.setPlayHead (&song);
        {
            SpinCycleEditor e (p); Loop loop { 48000, 120 }; juce::MidiBuffer m; juce::AudioBuffer<float> a (2, 512); const bool door = p.value ("door") > 0.5f; if (door) p.setParameter ("door", 0);
            const int blocks = (int) (secs * 48000 / 512);
            for (int i = 0; i < blocks; ++i) { if (door && i == blocks * 3 / 4) p.setParameter ("door", 1); song.ppq = i * 512.0 / 48000 * 2; if (quiet) a.clear(); else loop.fill (a); p.processBlock (a, m); if (i % 2 == 0) e.room.scene.tick (1024.0 / 48000); }
            if (kind == "machine")
            {
                const juce::Rectangle<float> area (0, 100, 512, 612); juce::Image img (juce::Image::ARGB, juce::roundToInt (area.getWidth() * scale), juce::roundToInt (area.getHeight() * scale), true); juce::Graphics g (img);
                g.addTransform (juce::AffineTransform::translation (-area.getX(), -area.getY()).scaled (scale)); auto& s = e.room.scene; s.drawTop (g); s.drawMachine (g); s.drawCat (g); s.drawBoot (g); write (img, f); p.setPlayHead (nullptr); continue;
            }
            const auto xy = juce::StringArray::fromTokens (w[2], ",", ""); const float fit = (float) e.getWidth() / LaundryRoom::W;
            write (e.createComponentSnapshot (juce::Rectangle<float> (xy[0].getFloatValue() * fit, xy[1].getFloatValue() * fit, xy[2].getFloatValue() * fit, xy[3].getFloatValue() * fit).toNearestInt(), true, scale / fit), f);
        }
        p.setPlayHead (nullptr);
    }
    temp.deleteRecursively(); return bad;
}
