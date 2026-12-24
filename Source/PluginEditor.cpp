#include "PluginEditor.h"
using namespace look;

Knob::Knob (SpinCycleProcessor& p, const juce::String& id, const juce::String& l, const juce::String& tip) : proc (p), label (l)
{
    addAndMakeVisible (slider);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxTextColourId, cream);
    slider.setTooltip (tip); slider.setTitle (l); slider.setWantsKeyboardFocus (true);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
    attach (id);
}
void Knob::attach (const juce::String& id)
{
    attachment.reset();
    auto* p = proc.apvts.getParameter (id);
    attachment = std::make_unique<juce::SliderParameterAttachment> (*p, slider);
    slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    slider.updateText();
}
void Knob::resized() { slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, getWidth(), 18); slider.setBounds (getLocalBounds().withTrimmedTop (18)); }
void Knob::paint (juce::Graphics& g) { g.setColour (mustard); g.setFont (font (12, true)); g.drawFittedText (label, getLocalBounds().removeFromTop (17), juce::Justification::centred, 1, 0.8f); }

Picker::Picker (SpinCycleProcessor& p, const juce::String& id, const juce::String& l, const juce::String& tip) : proc (p)
{
    box.addItemList (p.apvts.getParameter (id)->getAllValueStrings(), 1); box.setTooltip (tip);
    addAndMakeVisible (box);
    attach (id, l);
}
void Picker::attach (const juce::String& id, const juce::String& l)
{
    attachment.reset();
    attachment = std::make_unique<juce::ComboBoxParameterAttachment> (*proc.apvts.getParameter (id), box);
    label = l; box.setTitle (l); repaint();
}
void Picker::paint (juce::Graphics& g) { g.setColour (mustard); g.setFont (font (13, true)); g.drawText (label, 1, 0, getWidth(), 16, juce::Justification::centredLeft); }

Asker::Asker()
{
    setTitle ("Question"); setWantsKeyboardFocus (true); setFocusContainerType (FocusContainerType::keyboardFocusContainer);
    addChildComponent (field); addAndMakeVisible (yes); addAndMakeVisible (no);
    field.setFont (font (18)); field.setTitle ("Name"); field.setInputRestrictions (60); field.setJustification (juce::Justification::centredLeft);
    field.onTextChange = [this] { looked(); };
    field.onReturnKey = [this] { looked(); if (yes.isEnabled()) yes.onClick(); };
    field.onEscapeKey = [this] { close(); };
    no.onClick = [this] { close(); };
    yes.onClick = [this] { const auto d = done; const auto text = field.getText(); close(); if (d) d (text); };
    setVisible (false);
}
void Asker::open (const juce::String& t, Done d)
{
    title_ = t; done = std::move (d); note = {}; look_ = nullptr;
    yes.setEnabled (true); no.setVisible (true); field.setVisible (false);
    setVisible (true); toFront (false); resized(); repaint();
    if (isShowing()) grabKeyboardFocus();
}
void Asker::ask (const juce::String& t, const juce::String& button, Done d) { open (t, std::move (d)); yes.setButtonText (button); }
void Asker::tell (const juce::String& t) { open (t, nullptr); yes.setButtonText ("OK"); no.setVisible (false); }
void Asker::askName (const juce::String& t, const juce::String& start, Done d, std::function<std::pair<juce::String, juce::String> (const juce::String&)> look)
{
    open (t, std::move (d)); look_ = std::move (look);
    field.setVisible (true); field.setText (start, juce::dontSendNotification); field.selectAll(); looked();
    if (field.isShowing()) field.grabKeyboardFocus();
}
void Asker::looked()
{
    if (! look_) return;
    const auto [words, button] = look_ (field.getText());
    note = words; yes.setEnabled (button.isNotEmpty()); yes.setButtonText (button.isEmpty() ? "SAVE" : button); yes.setAlpha (button.isEmpty() ? 0.45f : 1.0f); repaint();
}
bool Asker::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey) { close(); return true; }
    if (k == juce::KeyPress::returnKey && yes.isEnabled()) { yes.onClick(); return true; }
    return false;
}
void Asker::resized()
{
    auto c = card().reduced (22, 16);
    auto buttons = c.removeFromBottom (32);
    yes.setBounds (buttons.removeFromRight (104)); buttons.removeFromRight (10); no.setBounds (buttons.removeFromRight (104));
    c.removeFromTop (34); field.setBounds (c.removeFromTop (32));
}
void Asker::paint (juce::Graphics& g)
{
    g.fillAll (ink.withAlpha (0.6f));
    const auto c = card().toFloat();
    g.setColour (cream); g.fillRoundedRectangle (c, 7); g.setColour (ink); g.drawRoundedRectangle (c, 7, 3);
    auto t = card().reduced (22, 16);
    g.setFont (font (19, true)); g.drawFittedText (title_, field.isVisible() ? t.removeFromTop (28) : t.withTrimmedBottom (40), juce::Justification::centredLeft, 3);
    if (note.isNotEmpty()) { g.setColour (red.darker (0.25f)); g.setFont (font (14)); g.drawFittedText (note, field.getBounds().translated (0, 34).withHeight (20), juce::Justification::centredLeft, 1); }
}

void Programmes::paint (juce::Graphics& g)
{
    const float w = (float) getWidth() / 6, h = (float) getHeight() / 2;
    for (int i = 0; i < wash::kProgrammes; ++i)
    {
        const auto cell = juce::Rectangle<float> (w * (float) (i % 6), h * (float) (i / 6), w, h).reduced (2);
        const bool on = i == chosen;
        g.setColour (on ? cream : i == over ? cream.withAlpha (0.25f) : cream.withAlpha (0.08f)); g.fillRoundedRectangle (cell, 6);
        if (on) { g.setColour (ink); g.drawRoundedRectangle (cell, 6, 2); }
        if (on && hasKeyboardFocus (true)) { g.setColour (mustard); g.drawRoundedRectangle (cell.reduced (2), 5, 2.5f); }
        LaundryScene::drawIcon (g, cell.withTrimmedBottom (20).reduced (0, 4), i, on ? ink : cream);
        g.setColour (on ? ink : cream); g.setFont (font (12.5f, on)); g.drawFittedText (wash::programmes()[(size_t) i].name, cell.withTrimmedTop (h - 25).toNearestInt(), juce::Justification::centred, 1, 0.8f);
    }
}
bool Programmes::keyPressed (const juce::KeyPress& k)
{
    const int d = k == juce::KeyPress::rightKey ? 1 : k == juce::KeyPress::leftKey ? -1 : k == juce::KeyPress::downKey ? 6 : k == juce::KeyPress::upKey ? -6 : 0;
    if (d == 0 || ! juce::isPositiveAndBelow (chosen + d, wash::kProgrammes)) return false;
    if (onPick) onPick (chosen + d);
    return true;
}

void Cupboard::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); g.fillAll (wall); g.setColour (wallDark); for (float y = 28; y < r.getHeight(); y += 40) g.fillRect (0.0f, y, r.getWidth(), 1.6f);
    g.setColour (ink); g.fillRoundedRectangle (r.withTrimmedTop (1).withTrimmedRight (10).withTrimmedBottom (8), 12); g.setColour (panel); g.fillRoundedRectangle (r.withTrimmedTop (1).withTrimmedRight (10).withTrimmedBottom (8).reduced (3), 10);
    g.setColour (panelLight); g.fillRoundedRectangle (10, 198, r.getWidth() - 30, 104, 8); g.fillRoundedRectangle (10, 414, r.getWidth() - 30, 112, 8);
}

LaundryRoom::LaundryRoom (SpinCycleProcessor& p) : scene (p), proc (p)
{
    addAndMakeVisible (scene); addAndMakeVisible (cupboard); addAndMakeVisible (rack);
    const auto k = [&] (const char* id, const char* name, const char* tip) { addAndMakeVisible (knobs.add (new Knob (p, id, name, tip))); knobs.getLast()->setComponentID (id); };
    k ("load",      "LOAD",       "How many pieces of sound go round at once. A new one going in pushes the oldest one out, on to the washing line.");
    k ("speed",     "SPEED",      "How fast the drum turns, by hand. Clothes tumble at 50 rpm and stick to the wall from about 61. Turning this takes the drum off ONE TURN.");
    k ("gravity",   "GRAVITY",    "What planet the machine is on. In space nothing ever lands. The Moon is 16%.");
    k ("water",     "WATER",      "Fills the drum. Clothes under water are muffled, and drift instead of falling. You can also drag the water itself.");
    k ("suds",      "SUDS",       "Foam, which is a soft echoey haze, and bubbles, which pop an octave or two up. Agitation makes more.");
    k ("heat",      "HEAT",       "Hot washes shrink things: up a fourth, a fifth, an octave. Freezing ones stretch them down. It happens a little at each landing. 20 to 40 is safe.");
    k ("softener",  "SOFTENER",   "Softens the edges of everything, and takes away the static and the bounce.");
    k ("fresh",     "NEW WASHING","How much of what comes in gets into a full drum. At 0% it keeps what it has.");
    k ("length",    "LENGTH",     "How much of each piece plays.");
    k ("iron",      "IRON",       "Flattens the timing. 0% is wherever things happen to land. 100% is exactly on the grid you pick in IRON TO, one at a time.");
    k ("insideOut", "INSIDE OUT", "How easily clothes turn inside out when they hit something. Inside-out ones play backwards.");
    k ("colourRun", "COLOUR RUN", "When two pieces knock together, the dye runs: each one plays with some of the other in it.");
    k ("fade",      "FADE",       "Clothes fade each time they play, until there is nothing left of them. 0% is colour-fast.");
    k ("wobble",    "WOBBLE",     "How much the pitch bends as things fly about, and as an uneven load shakes the machine.");
    k ("pocketLevel","POCKET",    "How loud the thing in the pocket is.");
    k ("width",     "WIDTH",      "Where a piece is in the drum is where you hear it. 0% is mono.");
    k ("mix",       "MIX",        "Dry to washed. At 50% both are at full level.");
    k ("level",     "LEVEL",      "Output level.");
    const auto c = [&] (const char* id, const char* name, const char* tip) { addAndMakeVisible (pickers.add (new Picker (p, id, name, tip))); };
    c ("chop",   "CHOP BY",     "Where to cut the incoming sound into pieces: at each hit, or in time with the song.");
    c ("turn",   "ONE TURN",    "How long the drum takes to go round once. The physics keep up with the tempo, so patterns stay put. By hand uses SPEED.");
    c ("ironTo", "IRON TO",     "The grid that IRON flattens to.");
    c ("cycle",  "WHOLE CYCLE", "Runs the whole wash in this many bars: fills, washes, rinses, drains, and spins faster and faster until it stops. Then starts again.");
    c ("pocket", "IN A POCKET", "Something somebody forgot. It makes its own noise, and knocks everything else about.");
    knob ("speed").slider.onDragStart = [this] { if (proc.value ("turn") > 0.5f) proc.setParameter ("turn", 0); };

    rack.onPick = [this] (int i) { programmeAttachment->setValueAsCompleteGesture ((float) i); };
    programmeAttachment = std::make_unique<juce::ParameterAttachment> (*p.apvts.getParameter ("programme"), [this] (float v) { rack.chosen = juce::roundToInt (v); rack.repaint(); }); programmeAttachment->sendInitialUpdate();
    turnAttachment = std::make_unique<juce::ParameterAttachment> (*p.apvts.getParameter ("turn"), [this] (float v) { knob ("speed").setAlpha (v > 0.5f ? 0.45f : 1.0f); }); turnAttachment->sendInitialUpdate();
    pocketAttachment = std::make_unique<juce::ParameterAttachment> (*p.apvts.getParameter ("pocket"), [this] (float v) { knob ("pocketLevel").setAlpha (v > 0.5f ? 1.0f : 0.45f); }); pocketAttachment->sendInitialUpdate();

    door.setTooltip ("Keeps what is in there going round for ever, and lets nothing else in. It is saved with your song."); door.setClickingTogglesState (true);
    door.onClick = [this] { doorAttachment->setValueAsCompleteGesture (door.getToggleState() ? 1.0f : 0.0f); };
    doorAttachment = std::make_unique<juce::ParameterAttachment> (*p.apvts.getParameter ("door"), [this] (float v) { door.setToggleState (v > 0.5f, juce::dontSendNotification); door.setButtonText (v > 0.5f ? "DOOR LOCKED" : "LOCK THE DOOR"); }); doorAttachment->sendInitialUpdate();
    kick.setTooltip ("Throws everything into the air. It all lands again, more or less at once.");
    kickAttachment = std::make_unique<juce::ParameterAttachment> (*p.apvts.getParameter ("kick"), [this] (float v) { kick.setToggleState (v > 0.5f, juce::dontSendNotification); });
    kick.onStateChange = [this]
    {
        const bool down = kick.isDown(); if (down == (bool) kick.getProperties()["was"]) return;
        kick.getProperties().set ("was", down);
        if (down) { kickAttachment->beginGesture(); kickAttachment->setValueAsPartOfGesture (1); } else { kickAttachment->setValueAsPartOfGesture (0); kickAttachment->endGesture(); }
    };
    dip.setButtonText ("LUCKY DIP"); dip.setTooltip ("Puts a hand in and pulls something out. Right-click to put it back. Leaves MIX, LEVEL, WIDTH and IRON alone."); dip.onClick = [this] { proc.luckyDip (dice); }; dip.onBack = [this] { proc.goBack(); };

    presets.setTitle ("Preset"); presets.setTooltip ("Presets, and the ones you have saved"); presets.beforeOpening = [this] { listPresets(); };
    presets.onChange = [this] { if (presets.getSelectedId() > 0) choosePreset (presets.getSelectedId()); }; presets.onPick = [this] (int id) { choosePreset (id); };
    listPresets(); prev.onClick = [this] { turnPreset (-1); }; next.onClick = [this] { turnPreset (1); }; prev.setTitle ("Previous preset"); next.setTitle ("Next preset");
    save.setTooltip ("Saves these settings as a preset of your own."); save.setTitle ("Save preset"); save.onClick = [this] { askToSave(); };
    for (auto* x : { (juce::Component*) &presets, (juce::Component*) &prev, (juce::Component*) &next, (juce::Component*) &save, (juce::Component*) &door, (juce::Component*) &kick, (juce::Component*) &dip }) addAndMakeVisible (x);
    addChildComponent (asker); setSize (W, H); startTimerHz (5);
}

// ---- presets. Built-in ones are 1 and up, yours 1001 and up; 9001 and 9002 are things to do.
void LaundryRoom::listPresets()
{
    mine = SpinCycleProcessor::savedPresets();
    presets.clear (juce::dontSendNotification);
    if (! mine.isEmpty())
    {
        presets.addSectionHeading ("Yours");
        for (int i = 0; i < mine.size(); ++i) presets.addItem (mine[i], 1001 + i);
        presets.addSectionHeading ("Built in");
    }
    int id = 0; for (const auto& q : factoryPresets()) presets.addItem (q.name, ++id);
    presets.addSeparator();
    const auto name = proc.savedPresetName();
    presets.addItem (mine.contains (name) ? "Delete \"" + name + "\"..." : juce::String ("Delete..."), 9001);
    presets.setItemEnabled (9001, mine.contains (name));
    presets.addItem ("Show my presets in Finder", 9002);
    showPreset();
}
void LaundryRoom::showPreset()
{
    shown = presetKey();
    const auto name = proc.savedPresetName();
    if (name.isEmpty()) presets.setSelectedId ((int) proc.apvts.state.getProperty ("preset", 0) + 1, juce::dontSendNotification);
    else if (const int i = mine.indexOf (name); i >= 0) presets.setSelectedId (1001 + i, juce::dontSendNotification);
    else { presets.setSelectedId (0, juce::dontSendNotification); presets.setText (name, juce::dontSendNotification); }   // since deleted, but still what this is
}
void LaundryRoom::choosePreset (int id)
{
    if (id == 9001) { showPreset(); askToDelete(); return; }
    if (id == 9002) { showPreset(); Shelves::presets().createDirectory(); Shelves::presets().revealToUser(); return; }
    if (id > 1000)
    {
        const auto name = mine[id - 1001];
        if (! proc.loadSavedPreset (name)) asker.tell ("\"" + name + "\" would not open. The file may be damaged or gone.");
    }
    else proc.loadPreset (id - 1);
    listPresets();
}
void LaundryRoom::turnPreset (int by)
{
    listPresets();
    const int all = mine.size() + (int) factoryPresets().size(), id = presets.getSelectedId();
    const int at = id > 1000 ? id - 1001 : id > 0 ? mine.size() + id - 1 : by > 0 ? -1 : 0, to = (at + by + all) % all;
    choosePreset (to < mine.size() ? 1001 + to : to - mine.size() + 1);
}
void LaundryRoom::askToSave()
{
    asker.askName ("Name this preset", proc.savedPresetName(),
        [this] (const juce::String& name)
        {
            if (! proc.savePreset (name)) asker.tell ("That could not be saved. Check that this folder can be written to: " + Shelves::presets().getFullPathName());
            listPresets();
        },
        [] (const juce::String& typed) -> std::pair<juce::String, juce::String>
        {
            const auto name = SpinCycleProcessor::tidyName (typed);
            if (name.isEmpty()) return { typed.trim().isEmpty() ? "" : "That name cannot be used.", "" };
            if (SpinCycleProcessor::presetFile (name).existsAsFile()) return { "You already have one called that. This replaces it.", "REPLACE" };
            return { name != typed.trim() ? "Saved as: " + name : juce::String(), "SAVE" };
        });
}
void LaundryRoom::askToDelete()
{
    const auto name = proc.savedPresetName();
    if (! mine.contains (name)) return;
    asker.ask ("Delete \"" + name + "\"? It goes to the Trash.", "DELETE", [this, name] (const juce::String&)
    {
        if (! SpinCycleProcessor::presetFile (name).moveToTrash()) asker.tell ("\"" + name + "\" could not be deleted.");
        listPresets();
    });
}
void LaundryRoom::timerCallback() { if (shown != presetKey()) listPresets(); }   // the host, or another Spin Cycle, may have changed things

void LaundryRoom::resized()
{
    constexpr int x0 = LaundryScene::kPanelX, y0 = LaundryScene::kPanelY; scene.setBounds (0, 0, W, H); cupboard.setBounds (x0, y0, W - x0, H - y0); asker.setBounds (0, 0, W, H);
    prev.setBounds (816, 14, 22, 28); presets.setBounds (841, 14, 160, 28); next.setBounds (1004, 14, 22, 28); save.setBounds (1029, 14, 45, 28);
    rack.setBounds (x0 + 9, y0 + 8, W - x0 - 28, 138);
    const int wide[] { 146, 84, 88, 98, 96 }; int x = x0 + 11; for (int i = 0; i < 5; ++i) { pickers[i]->setBounds (x, y0 + 149, wide[i], 44); x += wide[i] + 4; }
    for (int i = 0; i < knobs.size(); ++i) knobs[i]->setBounds (x0 + 12 + (i % 7) * 75, y0 + (i < 7 ? 201 : i < 14 ? 309 : 420), 74, i < 7 ? 100 : 102);
    door.setBounds (x0 + 320, y0 + 424, 212, 42); kick.setBounds (x0 + 320, y0 + 472, 103, 44); dip.setBounds (x0 + 429, y0 + 472, 103, 44);
}

SpinCycleEditor::SpinCycleEditor (SpinCycleProcessor& p) : AudioProcessorEditor (p), room (p)
{
    setLookAndFeel (&laf);
    addAndMakeVisible (room);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) LaundryRoom::W / LaundryRoom::H);
    setResizeLimits (LaundryRoom::W * 7 / 10, LaundryRoom::H * 7 / 10, LaundryRoom::W * 2, LaundryRoom::H * 2);
    setSize (LaundryRoom::W, LaundryRoom::H);
}
