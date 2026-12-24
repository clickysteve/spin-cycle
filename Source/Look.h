// Colours, lettering and controls. Flat inks, thick outlines, like the instructions that came with a 1970s washing machine.
#pragma once
#include <JuceHeader.h>

namespace look
{
using C = juce::Colour;
const C ink { 0xff22263d }, cream { 0xfffbeed3 }, wall { 0xffa9dbd3 }, wallDark { 0xff96cdc6 }, floorA { 0xfff6e3c5 }, floorB { 0xffe58a6d }, enamel { 0xfffdf6e6 }, enamelShade { 0xffe9dcc3 },
        red { 0xffe2513a }, mustard { 0xfff2b33d }, water { 0xff4fb0d9 }, waterDeep { 0xff2f86b8 }, panel { 0xff2b3f6b }, panelLight { 0xff3a5288 }, chrome { 0xffb9c3cc }, chromeDark { 0xff8996a3 }, drumDark { 0xff4a5470 }, drumLight { 0xff5d6887 };

inline juce::Font font (float size, bool bold = false)
{
   #if JUCE_MAC
    const juce::String face = "Futura";
   #else
    const juce::String face = juce::Font::getDefaultSansSerifFontName();
   #endif
    return juce::Font (juce::FontOptions (face, size, bold ? juce::Font::bold : juce::Font::plain));
}

// Letters drawn as one line each, so they can be piped like icing. Units: 1 high, about 0.7 wide.
inline juce::Path letter (char c)
{
    juce::Path p;
    const auto arc = [&] (float x, float y, float rx, float ry, float a, float b, bool start)
    { p.addCentredArc (x, y, rx, ry, 0, a * juce::MathConstants<float>::pi, b * juce::MathConstants<float>::pi, start); };
    switch (c)
    {
        case 'S': arc (0.3f, 0.26f, 0.28f, 0.26f, 0.35f, -1.0f, true); arc (0.3f, 0.76f, 0.3f, 0.24f, 0, 1.4f, false); break;
        case 'P': p.startNewSubPath (0, 1); p.lineTo (0, 0); p.lineTo (0.3f, 0); arc (0.3f, 0.29f, 0.3f, 0.29f, 0, 1, false); p.lineTo (0, 0.58f); break;
        case 'I': p.startNewSubPath (0.05f, 0); p.lineTo (0.05f, 1); break;
        case 'N': p.startNewSubPath (0, 1); p.lineTo (0, 0); p.lineTo (0.62f, 1); p.lineTo (0.62f, 0); break;
        case 'C': arc (0.4f, 0.5f, 0.4f, 0.5f, 0.28f, -1.28f, true); break;
        case 'Y': p.startNewSubPath (0, 0); p.lineTo (0.33f, 0.5f); p.lineTo (0.66f, 0); p.startNewSubPath (0.33f, 0.5f); p.lineTo (0.33f, 1); break;
        case 'L': p.startNewSubPath (0, 0); p.lineTo (0, 1); p.lineTo (0.5f, 1); break;
        case 'E': p.startNewSubPath (0.52f, 0); p.lineTo (0, 0); p.lineTo (0, 1); p.lineTo (0.54f, 1); p.startNewSubPath (0, 0.5f); p.lineTo (0.42f, 0.5f); break;
        default: break;
    }
    return p;
}

// The letters are in the wash too: each one leans, and goes on leaning when the drum turns.
inline void drawLogo (juce::Graphics& g, juce::Rectangle<float> area, float turn)
{
    const juce::String text = "SPIN CYCLE";
    const float size = area.getHeight();
    juce::Path all;
    float x = area.getX();
    for (int i = 0; i < text.length(); ++i)
    {
        if (text[i] == ' ') { x += size * 0.42f; continue; }
        const auto l = letter ((char) text[i]).createPathWithRoundedCorners (0.16f);
        const float w = l.getBounds().getRight(), lean = 0.10f * std::sin ((float) i * 2.1f + turn), hop = 0.05f * std::cos ((float) i * 1.7f + turn);
        all.addPath (l, juce::AffineTransform::rotation (lean, w * 0.5f, 0.5f).translated (0, hop).scaled (size).translated (x, area.getY()));
        x += (w + 0.36f) * size;
    }
    const auto round = [] (float w) { return juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); };
    g.setColour (ink);   g.strokePath (all, round (size * 0.32f));
    g.setColour (red);   g.strokePath (all, round (size * 0.21f));
    g.setColour (cream); g.strokePath (all, round (size * 0.05f), juce::AffineTransform::translation (-size * 0.03f, -size * 0.03f));
}

class Look : public juce::LookAndFeel_V4
{
public:
    Look()
    {
        setColour (juce::ComboBox::backgroundColourId, cream);
        setColour (juce::ComboBox::textColourId, ink);
        setColour (juce::PopupMenu::backgroundColourId, cream);
        setColour (juce::PopupMenu::textColourId, ink);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, red);
        setColour (juce::PopupMenu::highlightedTextColourId, cream);
        setColour (juce::TooltipWindow::backgroundColourId, cream);
        setColour (juce::TooltipWindow::textColourId, ink);
        setColour (juce::TooltipWindow::outlineColourId, ink);
        setColour (juce::Slider::textBoxTextColourId, cream);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId, red);
        setColour (juce::TextEditor::backgroundColourId, ink);
        setColour (juce::TextEditor::textColourId, cream);
        setColour (juce::TextEditor::focusedOutlineColourId, mustard);
        setColour (juce::CaretComponent::caretColourId, mustard);
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (15); }
    juce::Font getPopupMenuFont() override { return font (15); }
    juce::Font getLabelFont (juce::Label&) override { return font (13); }

    // A little porthole. It fills up with water as you turn it.
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float from, float to, juce::Slider& s) override
    {
        const auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3);
        const auto c = area.getCentre();
        const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f, angle = from + pos * (to - from);
        const bool on = s.isMouseOverOrDragging() || s.hasKeyboardFocus (true);
        const auto disc = [&] (float d) { return juce::Rectangle<float> (2 * d, 2 * d).withCentre (c); };
        g.setColour (ink);                         g.fillEllipse (disc (r));
        g.setColour (on ? juce::Colours::white : enamel); g.fillEllipse (disc (r - 1.8f));
        const float glass = r * 0.60f;
        g.setColour (ink); g.fillEllipse (disc (glass + 1.8f));
        g.setColour (drumDark); g.fillEllipse (disc (glass));
        {
            juce::Graphics::ScopedSaveState save (g); juce::Path hole; hole.addEllipse (disc (glass)); g.reduceClipRegion (hole);
            const float top = c.y + glass - 2 * glass * pos; juce::Path wave; wave.startNewSubPath (c.x - glass, c.y + glass + 2); wave.lineTo (c.x - glass, top);
            wave.quadraticTo (c.x - glass * 0.5f, top - 3, c.x, top); wave.quadraticTo (c.x + glass * 0.5f, top + 3, c.x + glass, top); wave.lineTo (c.x + glass, c.y + glass + 2); wave.closeSubPath();
            if (pos > 0.004f) { g.setColour (water); g.fillPath (wave); }
            g.setColour (juce::Colours::white.withAlpha (0.55f)); juce::Path shine; shine.addCentredArc (c.x, c.y, glass * 0.72f, glass * 0.72f, 0, -1.25f, -0.45f, true); g.strokePath (shine, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setColour (red); const auto tip = c.getPointOnCircumference (r - 2.5f, angle), root = c.getPointOnCircumference (glass + 2.0f, angle);
        g.drawLine ({ root, tip }, 5.0f);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b) override
    {
        const auto r = juce::Rectangle<int> (w, h).toFloat().reduced (1);
        g.setColour (b.isMouseOver (true) || b.hasKeyboardFocus (true) ? juce::Colours::white : cream); g.fillRoundedRectangle (r, 3);
        g.setColour (ink); g.drawRoundedRectangle (r, 3, 1.5f);
        juce::Path t; const float cx = (float) w - 13, cy = (float) h * 0.5f;
        t.addTriangle (cx - 4.5f, cy - 2.5f, cx + 4.5f, cy - 2.5f, cx, cy + 4);
        g.setColour (red); g.fillPath (t);
    }
    void positionComboBoxText (juce::ComboBox& b, juce::Label& l) override
    {
        l.setBounds (4, 1, b.getWidth() - 26, b.getHeight() - 2); l.setFont (getComboBoxFont (b));
    }
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced (1);
        g.setColour (down || b.getToggleState() ? mustard : over ? juce::Colours::white : cream); g.fillRoundedRectangle (r, 3);
        g.setColour (ink); g.drawRoundedRectangle (r, 3, 1.5f);
    }
    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        g.setColour (ink); g.setFont (font (14, true));
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4), juce::Justification::centred, 2);
    }
    juce::Rectangle<int> getTooltipBounds (const juce::String& text, juce::Point<int> at, juce::Rectangle<int> parent) override
    {
        const auto l = tip (text);
        const int w = (int) l.getWidth() + 18, h = (int) l.getHeight() + 14;
        return juce::Rectangle<int> (at.x > parent.getCentreX() ? at.x - w - 12 : at.x + 20, at.y > parent.getCentreY() ? at.y - h - 6 : at.y + 14, w, h).constrainedWithin (parent);
    }
    void drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h) override
    {
        g.fillAll (cream); g.setColour (ink); g.drawRect (0, 0, w, h, 2);
        tip (text).draw (g, juce::Rectangle<int> (w, h).toFloat().reduced (9, 7));
    }
private:
    static juce::TextLayout tip (const juce::String& text)
    {
        juce::AttributedString s; s.setWordWrap (juce::AttributedString::byWord); s.append (text, font (14), ink);
        juce::TextLayout l; l.createLayout (s, 270); return l;
    }
};
} // namespace look
