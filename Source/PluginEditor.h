#pragma once
#include "LaundryScene.h"

struct Knob : juce::Component
{
    Knob (SpinCycleProcessor&, const juce::String& id, const juce::String& label, const juce::String& tip);
    void attach (const juce::String& id);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
private:
    SpinCycleProcessor& proc; juce::String label;
    std::unique_ptr<juce::SliderParameterAttachment> attachment;
};

// The twelve programmes, as they are printed on the front.
struct Programmes : juce::Component, juce::SettableTooltipClient
{
    std::function<void (int)> onPick; int chosen = 0, over = -1;
    Programmes() { setTitle ("Programme"); setWantsKeyboardFocus (true); }
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent& e) override { over = at (e.getPosition()); repaint(); }
    void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { if (onPick) onPick (at (e.getPosition())); }
    bool keyPressed (const juce::KeyPress&) override;
    void focusGained (FocusChangeType) override { repaint(); }
    void focusLost (FocusChangeType) override { repaint(); }
    juce::String getTooltip() override { return over < 0 ? juce::String() : juce::String (wash::programmes()[(size_t) over].name) + ". " + wash::programmes()[(size_t) over].blurb; }
private:
    int at (juce::Point<int> p) const { return juce::jlimit (0, 5, p.x * 6 / juce::jmax (1, getWidth())) + 6 * juce::jlimit (0, 1, p.y * 2 / juce::jmax (1, getHeight())); }
};

struct Picker : juce::Component
{
    Picker (SpinCycleProcessor&, const juce::String& id, const juce::String& label, const juce::String& tip);
    void resized() override { box.setBounds (0, 18, getWidth(), getHeight() - 18); }
    void paint (juce::Graphics&) override;
    void attach (const juce::String& id, const juce::String& label);
    juce::ComboBox box;
private:
    SpinCycleProcessor& proc; juce::String label; std::unique_ptr<juce::ComboBoxParameterAttachment> attachment;
};

struct PresetBox : juce::ComboBox
{
    std::function<void()> beforeOpening;
    std::function<void (int)> onPick;   // unlike onChange, also when it is the one already showing
    void showPopup() override
    {
        if (beforeOpening) beforeOpening();
        auto menu = *getRootMenu();
        for (juce::PopupMenu::MenuItemIterator it (menu, true); it.next();) if (it.getItem().itemID != 0) it.getItem().isTicked = it.getItem().itemID == getSelectedId();
        menu.setLookAndFeel (&getLookAndFeel());
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()).withItemThatMustBeVisible (getSelectedId()),
            [safe = juce::Component::SafePointer<PresetBox> (this)] (int id) { if (safe != nullptr) { safe->hidePopup(); if (id > 0 && safe->onPick) safe->onPick (id); } });
    }
};

// A question, asked inside the plugin's own window: hosts do not always cope with a second one.
struct Asker : juce::Component
{
    Asker();
    using Done = std::function<void (const juce::String&)>;
    void ask (const juce::String& title, const juce::String& button, Done);                       // yes or no
    void askName (const juce::String& title, const juce::String& start, Done,                     // a name
                  std::function<std::pair<juce::String, juce::String> (const juce::String&)> look); // what to say about it, and the button's words (none: not allowed)
    void tell (const juce::String& title);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override { if (! card().contains (e.getPosition())) close(); }
    bool keyPressed (const juce::KeyPress&) override;
    void close() { setVisible (false); }
    juce::TextEditor field; juce::TextButton yes, no { "CANCEL" };
private:
    juce::Rectangle<int> card() const { return getLocalBounds().withSizeKeepingCentre (400, 178); }
    void open (const juce::String& title, Done); void looked();
    juce::String title_, note; Done done; std::function<std::pair<juce::String, juce::String> (const juce::String&)> look_;
};

// The front of the cupboard, with everything on it that is not on the machine.
struct Cupboard : juce::Component { Cupboard() { setOpaque (true); setInterceptsMouseClicks (false, false); } void paint (juce::Graphics&) override; };

// Right-click goes back.
struct DipButton : juce::TextButton
{
    std::function<void()> onBack;
    void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onBack) onBack(); } else juce::TextButton::mouseDown (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) juce::TextButton::mouseUp (e); }
};

class LaundryRoom : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1080, H = 716;
    explicit LaundryRoom (SpinCycleProcessor&);
    void paint (juce::Graphics& g) override { g.fillAll (look::wall); }
    void resized() override;
    void askToSave(); void askToDelete(); void choosePreset (int id);
    LaundryScene scene; Asker asker; PresetBox presets; juce::OwnedArray<Knob> knobs; juce::OwnedArray<Picker> pickers; juce::TextButton door { "LOCK THE DOOR" }, kick { "KICK IT" }; DipButton dip;
private:
    void timerCallback() override; void listPresets(); void showPreset(); void turnPreset (int by);
    Knob& knob (const char* id) { for (auto* k : knobs) if (k->getComponentID() == id) return *k; return *knobs[0]; }
    juce::String presetKey() const { return proc.savedPresetName() + "/" + proc.apvts.state.getProperty ("preset", 0).toString(); }
    SpinCycleProcessor& proc; Cupboard cupboard; Programmes rack; juce::TextButton prev { "<" }, next { ">" }, save { "SAVE" };
    juce::StringArray mine; juce::String shown; juce::Random dice;
    std::unique_ptr<juce::ParameterAttachment> programmeAttachment, doorAttachment, kickAttachment, turnAttachment, pocketAttachment;
};

class SpinCycleEditor : public juce::AudioProcessorEditor
{
public:
    explicit SpinCycleEditor (SpinCycleProcessor&);
    ~SpinCycleEditor() override { setLookAndFeel (nullptr); }
    void resized() override { room.setTransform (juce::AffineTransform::scale ((float) getWidth() / LaundryRoom::W)); room.setBounds (0, 0, LaundryRoom::W, LaundryRoom::H); }
    void paint (juce::Graphics& g) override { g.fillAll (look::wall); }
    look::Look laf;
    LaundryRoom room;
private:
    juce::TooltipWindow tips { this, 600 };
};
