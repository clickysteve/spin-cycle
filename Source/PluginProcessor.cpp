#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::File& Shelves::presets()
{
    static juce::File f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
       #if ! JUCE_MAC
        .getChildFile ("AMFAS")
       #endif
        .getChildFile ("Audio/Presets/AMFAS/Spin Cycle");
    return f;
}

static constexpr double kChops[] { 0, 2, 1, 0.5, 1.0 / 3, 0.25, 0.125 }, kTurns[] { 0, 16, 8, 4, 2, 1, 0.5, 0.25, 0.125 }, kIrons[] { 1, 0.5, 1.0 / 3, 0.25, 1.0 / 6, 0.125 }, kCycles[] { 0, 4, 8, 16, 32 };

juce::AudioProcessorValueTreeState::ParameterLayout SpinCycleProcessor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout out;
    const auto number = [&] (const String& id, const String& name, NormalisableRange<float> range, float def, std::function<String (float)> text)
    {
        out.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def,
            AudioParameterFloatAttributes().withStringFromValueFunction ([text] (float v, int) { return text (v); })
                                           .withValueFromStringFunction ([] (const String& s) { return s.trimCharactersAtStart ("x +").getFloatValue(); })));
    };
    const auto percent = [&] (const String& id, const String& name, float def) { number (id, name, { 0.0f, 100.0f, 0.1f }, def, [] (float v) { return String (roundToInt (v)) + "%"; }); };
    const auto choice = [&] (const String& id, const String& name, const StringArray& items, int def) { out.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def)); };
    const auto button = [&] (const String& id, const String& name) { out.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, false)); };
    StringArray names; for (const auto& p : wash::programmes()) names.add (p.name);

    choice ("programme", "Programme", names, 0);
    choice ("chop", "Chop By", { "When it hears a hit", "1/2", "1/4", "1/8", "1/8 triplet", "1/16", "1/32" }, 0);
    choice ("turn", "One Turn", { "By hand", "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/32" }, 4);
    number ("speed", "Speed", { 4.0f, 1200.0f, [] (float a, float b, float x) { return a * std::pow (b / a, x); }, [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); } }, 50, [] (float v) { return String (roundToInt (v)) + " rpm"; });
    choice ("ironTo", "Iron To", { "1/4", "1/8", "1/8 triplet", "1/16", "1/16 triplet", "1/32" }, 3);
    choice ("cycle", "Whole Cycle", { "Stay on this", "4 bars", "8 bars", "16 bars", "32 bars" }, 0);
    choice ("pocket", "In A Pocket", { "Nothing", "Loose change", "House keys", "Rubber duck", "A brick" }, 0);
    number ("load", "Load", { 1.0f, (float) wash::kMaxGarments, 1.0f }, 9, [] (float v) { return String (roundToInt (v)) + (roundToInt (v) == 1 ? " item" : " items"); });
    percent ("water", "Water", 30);
    number ("heat", "Heat", { 0.0f, 95.0f, 1.0f }, 30, [] (float v) { return String (roundToInt (v)) + String::fromUTF8 ("\xc2\xb0"); });
    percent ("suds", "Suds", 20); percent ("softener", "Softener", 15);
    number ("gravity", "Gravity", { 0.0f, 200.0f, 1.0f }, 100, [] (float v) { return v < 1 ? String ("Space") : std::abs (v - 16) < 1 ? String ("The Moon") : std::abs (v - 38) < 1 ? String ("Mars") : std::abs (v - 100) < 1 ? String ("Earth") : String (roundToInt (v)) + "%"; });
    percent ("fresh", "New Washing", 100);
    percent ("iron", "Iron", 60); percent ("insideOut", "Inside Out", 0); percent ("colourRun", "Colour Run", 0); percent ("fade", "Fade", 0); percent ("wobble", "Wobble", 15);
    number ("length", "Length", { 5.0f, 100.0f, 0.1f }, 100, [] (float v) { return String (roundToInt (v)) + "%"; });
    percent ("pocketLevel", "Pocket Level", 50); percent ("width", "Width", 100); percent ("mix", "Mix", 60);
    number ("level", "Level", { -24.0f, 12.0f, 0.1f }, 0, [] (float v) { return String (v, 1) + " dB"; });
    number ("peg", "Peg At", { 0.0f, 360.0f, 1.0f }, 0, [] (float v) { return String (roundToInt (v)) + String::fromUTF8 ("\xc2\xb0"); });
    button ("door", "Lock The Door"); button ("kick", "Kick It");
    return out;
}

SpinCycleProcessor::SpinCycleProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SpinCycle", layout()) {}

bool SpinCycleProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    return (in == mono || in == stereo) && (out == stereo || (out == mono && in == mono));
}
void SpinCycleProcessor::prepareToPlay (double sampleRate, int blockSize)
{
    spare.assign ((size_t) juce::jmax (1, blockSize), 0.0f);
    if (prepared && std::abs (sampleRate - engine.sampleRate()) < 0.1) return;   // hosts call this more than they need to, and the load should stay in
    auto load = std::make_unique<wash::Laundry>(); if (prepared && value ("door") > 0.5f && ! engine.waiting()) *load = engine.takeOut();
    engine.prepare (sampleRate); prepared = true; if (! load->empty()) engine.putIn (std::move (load));
}

wash::Controls SpinCycleProcessor::readControls() const
{
    wash::Controls c; const auto pick = [this] (const char* id) { return juce::roundToInt (value (id)); }; const auto part = [this] (const char* id) { return value (id) * 0.01f; };
    c.programme = pick ("programme"); c.chopBeats = kChops[juce::jlimit (0, 6, pick ("chop"))]; c.turnBeats = kTurns[juce::jlimit (0, 8, pick ("turn"))]; c.ironBeats = kIrons[juce::jlimit (0, 5, pick ("ironTo"))]; c.cycleBars = kCycles[juce::jlimit (0, 4, pick ("cycle"))];
    c.pocket = (wash::Pocket) pick ("pocket"); c.rpm = value ("speed"); c.load = pick ("load"); c.heat = value ("heat"); c.levelDb = value ("level"); c.peg = juce::degreesToRadians (value ("peg"));
    c.water = part ("water"); c.suds = part ("suds"); c.softener = part ("softener"); c.gravity = part ("gravity"); c.fresh = part ("fresh"); c.iron = part ("iron"); c.insideOut = part ("insideOut"); c.colourRun = part ("colourRun");
    c.fade = part ("fade"); c.wobble = part ("wobble"); c.length = part ("length"); c.pocketLevel = part ("pocketLevel"); c.width = part ("width"); c.mix = part ("mix");
    c.door = value ("door") > 0.5f; c.kick = value ("kick") > 0.5f;
    return c;
}

void SpinCycleProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    const juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(), ins = getTotalNumInputChannels(), outs = getTotalNumOutputChannels();
    if (n == 0 || outs == 0) return;
    host.known = host.playing = host.hasPpq = false;
    if (auto* head = getPlayHead())
        if (const auto p = head->getPosition())
        {
            host.known = true; host.playing = p->getIsPlaying();
            if (const auto bpm = p->getBpm(); bpm && *bpm > 0) host.bpm = *bpm;
            if (const auto ppq = p->getPpqPosition()) { host.ppq = *ppq; host.hasPpq = true; }
            if (const auto sig = p->getTimeSignature(); sig && sig->denominator > 0) host.barBeats = 4.0 * sig->numerator / sig->denominator;
        }
    const auto c = readControls(); auto* l = buffer.getWritePointer (0);
    if (outs > 1) { auto* r = buffer.getWritePointer (1); engine.process (l, ins > 1 ? r : l, l, r, n, c, host); return; }
    auto h = host;
    for (int at = 0; at < n;)   // mono out
    {
        const int some = juce::jmin (n - at, (int) spare.size()); h.ppq = host.ppq + at * host.bpm / 60.0 / getSampleRate();
        engine.process (l + at, l + at, l + at, spare.data(), some, c, h);
        for (int i = 0; i < some; ++i) l[at + i] = 0.5f * (l[at + i] + spare[(size_t) i]);
        at += some;
    }
}

void SpinCycleProcessor::setParameter (const juce::String& id, float plain)
{
    auto* r = apvts.getParameter (id); const float v = r->convertTo0to1 (r->getNormalisableRange().getRange().clipValue (plain));
    if (std::abs (r->getValue() - v) > 1e-6f) { r->beginChangeGesture(); r->setValueNotifyingHost (v); r->endChangeGesture(); }
}

// ---- presets
void SpinCycleProcessor::apply (const std::function<bool (const juce::String&, float&)>& find)
{
    for (auto* q : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q); r && ! isButton (r->paramID)) { float plain = r->convertFrom0to1 (r->getDefaultValue()); find (r->paramID, plain); setParameter (r->paramID, plain); }
}
void SpinCycleProcessor::loadPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) factoryPresets().size())) return;
    const auto& preset = factoryPresets()[(size_t) index];
    apply ([&] (const juce::String& id, float& plain) { for (const auto& [name, v] : preset.values) if (id == name) { plain = v; return true; } return false; });
    apvts.state.setProperty ("preset", index, nullptr); apvts.state.removeProperty ("savedPreset", nullptr);
}
juce::String SpinCycleProcessor::tidyName (const juce::String& name) { return juce::File::createLegalFileName (name.trim()).trimCharactersAtStart (". ").substring (0, 60).trim(); }
juce::StringArray SpinCycleProcessor::savedPresets()
{
    juce::StringArray names;
    for (const auto& f : Shelves::presets().findChildFiles (juce::File::findFiles, false, juce::String ("*") + kPresetEnding)) names.add (f.getFileName().dropLastCharacters ((int) std::strlen (kPresetEnding)));
    names.sortNatural(); return names;
}
SpinCycleProcessor::Values SpinCycleProcessor::values() const
{
    Values v; for (auto* q : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q); r && ! isButton (r->paramID)) v.emplace_back (r->paramID, r->convertFrom0to1 (r->getValue()));
    return v;
}
bool SpinCycleProcessor::savePreset (const juce::String& wanted)
{
    const auto name = tidyName (wanted); if (name.isEmpty()) return false;
    juce::XmlElement xml ("SpinCyclePreset"); xml.setAttribute ("version", 1);
    for (const auto& [id, v] : values()) { auto* e = xml.createNewChildElement ("set"); e->setAttribute ("id", id); e->setAttribute ("value", (double) v); }
    if (! Shelves::presets().createDirectory() || ! xml.writeTo (presetFile (name))) return false;
    apvts.state.setProperty ("savedPreset", name, nullptr); return true;
}
bool SpinCycleProcessor::loadSavedPreset (const juce::String& name)
{
    const auto xml = juce::parseXML (presetFile (name));
    if (xml == nullptr || ! xml->hasTagName ("SpinCyclePreset")) return false;
    apply ([&] (const juce::String& id, float& plain)
    {
        const auto* e = xml->getChildByAttribute ("id", id); const double none = std::numeric_limits<double>::quiet_NaN(), v = e ? e->getDoubleAttribute ("value", none) : none;
        if (! std::isfinite (v)) return false;
        plain = (float) v; return true;
    });
    apvts.state.setProperty ("savedPreset", name, nullptr); return true;
}

// Rummages about, but leaves the volume, the mix and how it keeps time alone, so that it is always a surprise and never a shock.
void SpinCycleProcessor::luckyDip (juce::Random& dice)
{
    before.push_back (values()); if (before.size() > 30) before.erase (before.begin());
    const auto often = [&] (float chance, float a, float b, float otherwise) { return dice.nextFloat() < chance ? a + (b - a) * dice.nextFloat() : otherwise; };
    setParameter ("programme", (float) dice.nextInt (wash::kProgrammes)); setParameter ("chop", (float) std::array<int, 6> { 0, 0, 3, 3, 5, 5 }[(size_t) dice.nextInt (6)]);
    setParameter ("turn", (float) std::array<int, 8> { 2, 3, 3, 4, 4, 4, 5, 6 }[(size_t) dice.nextInt (8)]); setParameter ("load", (float) (4 + dice.nextInt (11)));
    setParameter ("water", often (0.7f, 5, 85, 0)); setParameter ("heat", often (0.4f, 0, 95, 30)); setParameter ("suds", often (0.6f, 5, 90, 0)); setParameter ("softener", often (0.5f, 5, 80, 10)); setParameter ("gravity", often (0.4f, 10, 180, 100));
    setParameter ("fresh", often (0.4f, 10, 90, 100)); setParameter ("insideOut", often (0.35f, 20, 100, 0)); setParameter ("colourRun", often (0.35f, 20, 100, 0)); setParameter ("fade", often (0.25f, 10, 60, 0)); setParameter ("wobble", often (0.5f, 5, 70, 10));
    setParameter ("length", often (0.35f, 15, 90, 100)); setParameter ("pocket", dice.nextFloat() < 0.25f ? (float) (1 + dice.nextInt (4)) : 0.0f); setParameter ("peg", often (0.3f, 0, 359, 0));
}
bool SpinCycleProcessor::goBack()
{
    if (before.empty()) return false;
    const auto was = before.back(); before.pop_back(); for (const auto& [id, v] : was) setParameter (id, v); return true;
}

// ---- the project file. If the door is locked, the washing goes in too, so that the loop is still there tomorrow.
void SpinCycleProcessor::getStateInformation (juce::MemoryBlock& out)
{
    engine.tidyUp();
    const auto xml = apvts.copyState().createXml(); if (! xml) return;
    for (auto* e : xml->getChildIterator()) if (e->getStringAttribute ("id") == "kick") e->setAttribute ("value", 0);
    if (value ("door") > 0.5f && engine.waiting()) for (const auto& e : folded) xml->addChildElement (new juce::XmlElement (e));
    else if (value ("door") > 0.5f)
        for (const auto& f : engine.takeOut())
        {
            juce::AudioBuffer<float> b (2, (int) f.l.size()); b.copyFrom (0, 0, f.l.data(), b.getNumSamples()); b.copyFrom (1, 0, f.r.data(), b.getNumSamples());
            const float loud = juce::jmax (1.0f, b.getMagnitude (0, b.getNumSamples())); b.applyGain (1 / loud);
            juce::MemoryBlock data; juce::FlacAudioFormat flac;
            { std::unique_ptr<juce::OutputStream> s = std::make_unique<juce::MemoryOutputStream> (data, false);
              if (auto w = flac.createWriterFor (s, juce::AudioFormatWriterOptions().withSampleRate (juce::roundToInt (f.rate)).withNumChannels (2).withBitsPerSample (24))) w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
            auto* e = xml->createNewChildElement ("garment"); e->setAttribute ("kind", f.kind); e->setAttribute ("colour", f.colour); e->setAttribute ("low", f.low); e->setAttribute ("high", f.high); e->setAttribute ("life", f.life);
            e->setAttribute ("size", f.size); e->setAttribute ("insideOut", f.insideOut); e->setAttribute ("loud", loud); e->setAttribute ("rate", f.rate); e->setAttribute ("sound", data.toBase64Encoding());
        }
    copyXmlToBinary (*xml, out);
}
void SpinCycleProcessor::setStateInformation (const void* data, int size)
{
    engine.tidyUp();
    const auto xml = getXmlFromBinary (data, size);
    if (! xml || ! xml->hasTagName (apvts.state.getType())) return;
    auto load = std::make_unique<wash::Laundry>();
    folded.clear();
    while (auto* e = xml->getChildByName ("garment"))
    {
        juce::MemoryBlock block; folded.push_back (*e);
        if (load->size() < (size_t) wash::kMaxGarments && block.fromBase64Encoding (e->getStringAttribute ("sound")))
        {
            juce::FlacAudioFormat flac; const std::unique_ptr<juce::AudioFormatReader> r (flac.createReaderFor (new juce::MemoryInputStream (block, false), true));
            if (r && r->sampleRate > 0 && r->lengthInSamples > 64 && r->lengthInSamples < (juce::int64) (r->sampleRate * 3))
            {
                const int n = (int) r->lengthInSamples; juce::AudioBuffer<float> b (2, n + 8); b.clear(); r->read (&b, 0, n, 0, true, true); b.applyGain ((float) e->getDoubleAttribute ("loud", 1));
                // sped up or slowed down to the engine's rate if that is known yet, or by the engine if not
                const double to = prepared ? engine.sampleRate() : r->sampleRate, by = r->sampleRate / to; const int m = (int) (n / by); wash::Fragment f; f.rate = to;
                for (int c = 0; c < 2; ++c) { auto& a = c == 0 ? f.l : f.r; a.resize ((size_t) m); if (std::abs (by - 1) < 1e-9) std::copy_n (b.getReadPointer (c), m, a.begin()); else { juce::LagrangeInterpolator i; i.process (by, b.getReadPointer (c), a.data(), m); } }
                f.kind = e->getIntAttribute ("kind"); f.colour = e->getIntAttribute ("colour"); f.low = (float) e->getDoubleAttribute ("low"); f.high = (float) e->getDoubleAttribute ("high"); f.life = (float) e->getDoubleAttribute ("life", 1); f.size = e->getIntAttribute ("size"); f.insideOut = e->getBoolAttribute ("insideOut");
                load->push_back (std::move (f));
            }
        }
        xml->removeChildElement (e, true);
    }
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    if (! load->empty()) engine.putIn (std::move (load));
}

juce::AudioProcessorEditor* SpinCycleProcessor::createEditor() { return new SpinCycleEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SpinCycleProcessor(); }
