#include "LaundryScene.h"
using namespace look;
using juce::Point; using juce::Rectangle; using juce::PathStrokeType; using T = juce::AffineTransform;

static void inked (juce::Graphics& g, const juce::Path& p, C c, float w = 2.4f) { g.setColour (c); g.fillPath (p); g.setColour (ink); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved)); }
static juce::Path box (float x, float y, float w, float h, float r) { juce::Path p; p.addRoundedRectangle (x, y, w, h, r); return p; }
static juce::Path oval (float x, float y, float rx, float ry) { juce::Path p; p.addEllipse (x - rx, y - ry, 2 * rx, 2 * ry); return p; }
static void arc (juce::Graphics& g, Point<float> c, float r, float from, float to, float w, C col) { juce::Path p; p.addCentredArc (c.x, c.y, r, r, 0, from, to, true); g.setColour (col); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); }

C LaundryScene::dye (int i)
{
    static const C d[] { C (0xffe2513a), C (0xfff2b33d), C (0xff2f9c8f), C (0xfff28fa8), C (0xff4a7fd0), C (0xff7cb052), C (0xfff08a3c), C (0xff9466b8) };
    return d[i & 7];
}

LaundryScene::LaundryScene (SpinCycleProcessor& p) : proc (p) { setTitle ("Washing machine"); tick (0); startTimerHz (45); }

void LaundryScene::timerCallback()
{
    const double t = juce::Time::getMillisecondCounterHiRes() * 0.001; tick (last > 0 ? juce::jlimit (0.0, 0.1, t - last) : 0.0); last = t;
    proc.engine.tidyUp();
}
void LaundryScene::tick (double seconds)
{
    proc.engine.look (now); clock += seconds; const float s = (float) seconds;
    logo += s * juce::jlimit (-9.0f, 9.0f, now.omega * 0.5f);
    const float want = juce::jlimit (0.0f, 1.0f, (std::abs (now.shakeX) + std::abs (now.shakeY)) * 9 + (std::abs (now.rpm) > 300 ? 0.45f : 0.0f)); alarm += (want - alarm) * juce::jmin (1.0f, s * (want > alarm ? 9.0f : 0.8f));
    bootAt += ((grab.first == Part::boot || proc.value ("kick") > 0.5f ? 1.0f : 0.0f) - bootAt) * juce::jmin (1.0f, s * 22); handleAt += ((proc.value ("door") > 0.5f ? 1.0f : 0.0f) - handleAt) * juce::jmin (1.0f, seconds > 0 ? s * 16 : 1.0f);
    for (size_t i = 0; i < now.line.size(); ++i) { if (now.line[i].id != lineIds[i]) { lineIds[i] = now.line[i].id; dropped[i] = 0; } dropped[i] += s; }
    repaint (0, 0, kPanelX, getHeight()); repaint (kPanelX, 0, getWidth() - kPanelX, kPanelY);
}

// ---- clothes. Each is drawn about its middle, one unit from there to the edge
struct Cut { juce::Path shape, seams; };
static const Cut& cut (int kind)
{
    static const std::array<Cut, wash::numKinds> all = []
    {
        std::array<Cut, wash::numKinds> a;
        { auto& p = a[wash::sock].shape; p.startNewSubPath (-0.42f, -1); p.lineTo (0.22f, -1); p.lineTo (0.22f, 0.05f); p.cubicTo (0.3f, 0.3f, 0.95f, 0.3f, 0.95f, 0.66f); p.cubicTo (0.95f, 1.0f, 0.5f, 0.98f, 0.1f, 0.95f); p.cubicTo (-0.5f, 0.9f, -0.5f, 0.4f, -0.42f, 0.1f); p.closeSubPath(); auto& s = a[wash::sock].seams; s.startNewSubPath (-0.42f, -0.72f); s.lineTo (0.22f, -0.72f); }
        { auto& p = a[wash::undies].shape; p.startNewSubPath (-0.95f, -0.62f); p.lineTo (0.95f, -0.62f); p.lineTo (0.92f, -0.1f); p.cubicTo (0.5f, 0.05f, 0.3f, 0.3f, 0.24f, 0.7f); p.lineTo (-0.24f, 0.7f); p.cubicTo (-0.3f, 0.3f, -0.5f, 0.05f, -0.92f, -0.1f); p.closeSubPath(); auto& s = a[wash::undies].seams; s.startNewSubPath (-0.94f, -0.4f); s.lineTo (0.94f, -0.4f); }
        { auto& p = a[wash::tee].shape; p.startNewSubPath (-0.3f, -0.85f); p.quadraticTo (0, -0.55f, 0.3f, -0.85f); p.lineTo (0.98f, -0.48f); p.lineTo (0.76f, 0.0f); p.lineTo (0.52f, -0.13f); p.lineTo (0.54f, 0.88f); p.lineTo (-0.54f, 0.88f); p.lineTo (-0.52f, -0.13f); p.lineTo (-0.76f, 0.0f); p.lineTo (-0.98f, -0.48f); p.closeSubPath(); auto& s = a[wash::tee].seams; s.startNewSubPath (-0.54f, 0.74f); s.lineTo (0.54f, 0.74f); }
        { auto& p = a[wash::jumper].shape; p.startNewSubPath (-0.28f, -0.88f); p.lineTo (0.28f, -0.88f); p.cubicTo (0.7f, -0.8f, 0.85f, -0.4f, 1.0f, 0.5f); p.lineTo (0.7f, 0.6f); p.lineTo (0.5f, 0.0f); p.lineTo (0.52f, 0.86f); p.lineTo (-0.52f, 0.86f); p.lineTo (-0.5f, 0.0f); p.lineTo (-0.7f, 0.6f); p.lineTo (-1.0f, 0.5f); p.cubicTo (-0.85f, -0.4f, -0.7f, -0.8f, -0.28f, -0.88f); p.closeSubPath(); auto& s = a[wash::jumper].seams; s.startNewSubPath (-0.52f, 0.62f); s.lineTo (0.52f, 0.62f); s.startNewSubPath (-0.3f, -0.68f); s.quadraticTo (0, -0.52f, 0.3f, -0.68f); }
        { auto& p = a[wash::jeans].shape; p.startNewSubPath (-0.56f, -1); p.lineTo (0.56f, -1); p.lineTo (0.74f, 0.98f); p.lineTo (0.2f, 1.0f); p.lineTo (0, -0.2f); p.lineTo (-0.2f, 1.0f); p.lineTo (-0.74f, 0.98f); p.closeSubPath(); auto& s = a[wash::jeans].seams; s.startNewSubPath (-0.57f, -0.8f); s.lineTo (0.57f, -0.8f); s.startNewSubPath (0, -0.8f); s.lineTo (0, -0.2f); s.startNewSubPath (-0.54f, -0.45f); s.quadraticTo (-0.25f, -0.45f, -0.22f, -0.78f); s.startNewSubPath (0.54f, -0.45f); s.quadraticTo (0.25f, -0.45f, 0.22f, -0.78f); }
        { auto& p = a[wash::towel].shape; p.startNewSubPath (-0.72f, -0.98f); p.quadraticTo (0, -0.88f, 0.72f, -0.98f); p.quadraticTo (0.62f, 0, 0.74f, 0.96f); p.quadraticTo (0, 0.86f, -0.74f, 0.96f); p.quadraticTo (-0.62f, 0, -0.72f, -0.98f); p.closeSubPath(); auto& s = a[wash::towel].seams; s.startNewSubPath (-0.67f, 0.62f); s.quadraticTo (0, 0.54f, 0.67f, 0.62f); s.startNewSubPath (-0.68f, 0.74f); s.quadraticTo (0, 0.66f, 0.68f, 0.74f); }
        for (auto& c : a) c.shape = c.shape.createPathWithRoundedCorners (0.12f);
        return a;
    }();
    return all[(size_t) juce::jlimit (0, wash::numKinds - 1, kind)];
}

void LaundryScene::drawGarment (juce::Graphics& g, Point<float> at, float size, float angle, const wash::Picture::Thing& t, T squash)
{
    const auto& c = cut (t.kind); const auto place = T::scale (size).rotated (angle).followedBy (squash).translated (at);
    // washed-out clothes go pale, wet ones go dark, and an inside-out one shows the wrong side
    auto col = t.kind == wash::jeans ? dye (4).interpolatedWith (dye (t.colour), 0.25f) : dye (t.colour);
    col = col.interpolatedWith (cream, juce::jlimit (0.0f, 0.85f, (1 - t.life) * 0.9f)).darker (t.wet * 0.18f); auto trim = t.colour % 3 == 0 ? cream : t.colour % 3 == 1 ? red : mustard; if (t.kind == wash::jeans) trim = mustard;
    if (t.insideOut) { col = col.interpolatedWith (cream, 0.45f); trim = ink.withAlpha (0.65f); }
    auto shape = c.shape; shape.applyTransform (place); auto seams = c.seams; seams.applyTransform (place);
    if (t.glow > 0.03f) { g.setColour (juce::Colours::white.withAlpha (juce::jmin (0.95f, t.glow * 1.3f))); g.strokePath (shape, PathStrokeType (4 + 7 * t.glow, PathStrokeType::curved)); }
    g.setColour (col); g.fillPath (shape);
    {
        juce::Graphics::ScopedSaveState save (g); g.reduceClipRegion (shape);
        if (! t.insideOut && t.kind != wash::jeans)
        {
            juce::Path pattern;
            if (t.kind == wash::sock || t.kind == wash::jumper) for (int i = 0; i < 3; ++i) pattern.addRectangle (-1.1f, -0.35f + 0.42f * (float) i, 2.2f, 0.17f);
            else if (t.colour % 2 == 0) for (int i = 0; i < 9; ++i) pattern.addEllipse (-0.7f + 0.55f * (float) (i % 3) + (i / 3 == 1 ? 0.25f : 0.0f), -0.5f + 0.5f * (float) (i / 3), 0.2f, 0.2f);
            pattern.applyTransform (place); g.setColour (trim.interpolatedWith (cream, (1 - t.life) * 0.7f)); g.fillPath (pattern);
        }
        if (t.stain >= 0 && t.stain != t.colour) { juce::Path s; s.addEllipse (-0.75f, -0.1f, 0.85f, 0.7f); s.addEllipse (0.05f, -0.75f, 0.5f, 0.55f); s.addEllipse (0.2f, 0.35f, 0.4f, 0.35f); s.applyTransform (place); g.setColour (dye (t.stain).withAlpha (0.8f)); g.fillPath (s); }
    }
    if (t.insideOut) { juce::Path dashed; const float d[] { size * 0.14f, size * 0.12f }; auto inner = c.shape; inner.applyTransform (T::scale (0.8f).followedBy (place)); PathStrokeType (1.3f).createDashedStroke (dashed, inner, d, 2); g.setColour (trim); g.fillPath (dashed);
                       auto label = box (-0.13f, -0.55f, 0.26f, 0.3f, 0.03f); label.applyTransform (place); inked (g, label, juce::Colours::white, 1.2f); }
    else { g.setColour (t.kind == wash::jeans ? mustard : ink.withAlpha (0.75f)); g.strokePath (seams, PathStrokeType (juce::jmax (1.0f, size * 0.05f))); }
    g.setColour (ink); g.strokePath (shape, PathStrokeType (juce::jlimit (1.6f, 2.6f, size * 0.075f), PathStrokeType::curved));
}

void LaundryScene::drawThing (juce::Graphics& g, const wash::Picture::Thing& t, wash::Pocket kind) const
{
    const Point<float> at { t.x * kDrum, t.y * kDrum }; const float r = t.r * kDrum; juce::Graphics::ScopedSaveState save (g); g.addTransform (T::scale (r).rotated (kind == wash::Pocket::duck ? 0.35f * std::sin (t.angle) : t.angle).translated (at)); const float w = 2.2f / r;
    switch (kind)
    {
        case wash::Pocket::change: inked (g, oval (0, 0, 1, 1), mustard, w); g.setColour (ink); g.setFont (font (1.5f, true)); g.drawText ("5", Rectangle<float> (-1, -1, 2, 2), juce::Justification::centred); break;
        case wash::Pocket::keys: { juce::Path k; k.addEllipse (-1.1f, -0.55f, 1.0f, 1.0f); k.addRectangle (-0.15f, -0.18f, 1.4f, 0.26f); k.addRectangle (0.75f, 0.05f, 0.2f, 0.38f); k.addRectangle (1.05f, 0.05f, 0.2f, 0.28f); inked (g, k, mustard, w); juce::Path j; j.addEllipse (-0.9f, -0.35f, 0.5f, 0.5f); inked (g, j, drumDark, w); break; }
        case wash::Pocket::duck: { juce::Path b; b.startNewSubPath (-1.05f, 0.0f); b.cubicTo (-0.9f, 1.1f, 0.8f, 1.1f, 0.85f, 0.25f); b.cubicTo (0.85f, -0.1f, 0.4f, 0.0f, 0.2f, 0.05f); b.cubicTo (-0.3f, 0.2f, -0.7f, 0.2f, -1.05f, 0.0f); b.closeSubPath(); inked (g, b, C (0xffffcf3a), w); inked (g, oval (0.42f, -0.42f, 0.52f, 0.52f), C (0xffffcf3a), w); juce::Path k; k.startNewSubPath (0.85f, -0.5f); k.lineTo (1.35f, -0.32f); k.lineTo (0.88f, -0.18f); k.closeSubPath(); inked (g, k, C (0xfff08a3c), w); g.setColour (ink); g.fillEllipse (0.48f, -0.68f, 0.2f, 0.22f); break; }
        case wash::Pocket::brick: inked (g, box (-1.05f, -0.62f, 2.1f, 1.24f, 0.08f), C (0xffbb5a3c), w); for (float x : { -0.6f, 0.0f, 0.6f }) { g.setColour (ink.withAlpha (0.75f)); g.fillEllipse (x - 0.17f, -0.17f, 0.34f, 0.34f); } break;
        case wash::Pocket::nothing: default: break;
    }
}

// ---- the room
void LaundryScene::drawRoom (juce::Graphics& g) const
{
    const float w = (float) getWidth(), h = (float) getHeight(), floor = 640;
    g.setColour (wall); g.fillRect (0.0f, 0.0f, w, floor); g.setColour (wallDark);
    for (int y = 0; y <= 640; y += 40) g.fillRect (0.0f, (float) y, w, 1.6f);
    for (int j = 0; j < 16; ++j) for (int x = (j & 1) * 30; x < getWidth(); x += 60) g.fillRect ((float) x, (float) j * 40, 1.6f, 40.0f);
    // lino, going away from you
    {
        juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (0, (int) floor, getWidth(), getHeight() - (int) floor); g.setColour (floorA); g.fillRect (0.0f, floor, w, h - floor); g.setColour (floorB);
        const auto px = [&] (float i, float y) { return 276 + (i - 6.0f) * juce::jmap (y, floor, h, 52.0f, 86.0f); }; const float ys[] { floor, floor + 22, floor + 50, h + 6 };
        for (int j = 0; j < 3; ++j) for (int i = -2; i < 18; ++i) if ((i + j) & 1) { juce::Path t; const float a = (float) i, y0 = ys[j], y1 = ys[j + 1]; t.addQuadrilateral (px (a, y0), y0, px (a + 1, y0), y0, px (a + 1, y1), y1, px (a, y1), y1); g.fillPath (t); }
    }
    inked (g, box (-6, floor - 12, w + 12, 13, 0), cream, 2.2f);
    drawLogo (g, { 28, 26, 400, 47 }, logo);
    g.setColour (ink); g.setFont (font (14)); g.drawText ("Sound goes in. Sound goes round.   v" SC_VERSION_LABEL, Rectangle<float> (27, 88, 330, 18), juce::Justification::centredLeft);
}

void LaundryScene::drawLine (juce::Graphics& g) const
{
    juce::Path rope; rope.startNewSubPath (528, 62); rope.quadraticTo (798, 90, 1068, 62); g.setColour (ink); g.strokePath (rope, PathStrokeType (3.6f)); g.setColour (cream); g.strokePath (rope, PathStrokeType (1.4f));
    for (float x : { 528.0f, 1068.0f }) inked (g, oval (x, 62, 5, 5), chrome, 2);
    bool any = false;
    for (int i = 0; i < wash::kLine; ++i)
    {
        const auto& t = now.line[(size_t) i]; if (! t.live) continue;
        any = true; const auto at = onLine (i); const bool over = hover == std::pair { Part::line, i }; const float since = dropped[(size_t) i], swing = 0.07f * std::sin ((float) clock * 1.9f + (float) i) + 0.45f * std::exp (-since * 2.2f) * std::sin (since * 9), size = over ? 29.0f : 26.0f;
        auto shown = t; shown.wet = 0; shown.glow = over ? 0.7f : 0.0f; drawGarment (g, at + Point<float> (-std::sin (swing) * size, std::cos (swing) * size), size, swing, shown);
        for (float side : { -0.4f, 0.4f }) inked (g, box (at.x + side * size * (t.kind == wash::sock ? 0.5f : 1.0f) - 2.5f - (t.kind == wash::sock ? 3.0f : 0.0f), at.y - 7, 5, 14, 1.5f), C (0xffe0a96a), 1.4f);
    }
    if (! any) { g.setColour (ink.withAlpha (0.6f)); g.setFont (font (13)); g.drawText ("What comes out of the machine hangs here. Click it to put it back in.", Rectangle<float> (540, 92, 520, 20), juce::Justification::centred); }
}

void LaundryScene::drawCat (juce::Graphics& g) const
{
    juce::Graphics::ScopedSaveState save (g); const float up = alarm > 0.5f ? 1.0f : 0.0f, breath = std::sin ((float) clock * 1.6f) * 0.7f, t = (float) clock; const bool awake = std::abs (now.rpm) > 85 || alarm > 0.15f || hover.first == Part::cat;
    g.addTransform (T::translation (shake().x * 1.25f + 418 + (up > 0 ? 1.4f * std::sin (t * 47) : 0.0f), 171 + shake().y));
    const C fur (0xfff0943f), dark (0xffc9692a), pink (0xfff28fa8);
    juce::Path tail; tail.startNewSubPath (34, -10); if (up > 0) tail.cubicTo (52, -16, 44, -44, 54, -62); else tail.cubicTo (56, -4, 60, 14 + 5 * std::sin (t * 1.3f), 50, 26);
    g.setColour (ink); g.strokePath (tail, PathStrokeType (up > 0 ? 17.0f : 11.5f, PathStrokeType::curved, PathStrokeType::rounded)); g.setColour (fur); g.strokePath (tail, PathStrokeType (up > 0 ? 12.5f : 7.0f, PathStrokeType::curved, PathStrokeType::rounded));
    juce::Path body;
    if (up > 0)
    {   // every hair on end
        body.startNewSubPath (-30, 0); body.lineTo (-26, -22); for (int i = 0; i <= 8; ++i) { const float a = (float) i / 8, x = -26 + 62 * a, y = -26 - 22 * std::sin (a * wash::kPi); body.lineTo (x, y - 7); body.lineTo (x + 4, y + 2); } body.lineTo (38, 0); body.lineTo (28, 0); body.lineTo (24, -12); body.lineTo (-14, -12); body.lineTo (-18, 0); body.closeSubPath();
    }
    else { body.startNewSubPath (-32, 0); body.cubicTo (-38, -30 - breath, 4, -40 - breath, 24, -28 - breath); body.cubicTo (42, -20, 42, 0, 34, 0); body.closeSubPath(); }
    inked (g, body, fur);
    g.setColour (dark); for (int i = 0; i < 3; ++i) { juce::Path s; const float x = 0.0f + 10 * (float) i, y = up > 0 ? -40.0f : -31.0f; s.startNewSubPath (x, y); s.lineTo (x + 2, y + 10); g.strokePath (s, PathStrokeType (3.4f, PathStrokeType::curved, PathStrokeType::rounded)); }
    const float hx = -30, hy = up > 0 ? -38.0f : awake ? -27.0f : -15.0f;
    juce::Path head; head.startNewSubPath (hx - 16, hy - 6); head.lineTo (hx - 15, hy - 23); head.lineTo (hx - 5, hy - 13); head.lineTo (hx + 5, hy - 13); head.lineTo (hx + 15, hy - 23); head.lineTo (hx + 16, hy - 6); head.cubicTo (hx + 19, hy + 14, hx - 19, hy + 14, hx - 16, hy - 6); head.closeSubPath(); inked (g, head.createPathWithRoundedCorners (2.5f), fur);
    g.setColour (ink); const bool blink = std::fmod (t, 4.3f) < 0.13f;
    for (float side : { -1.0f, 1.0f })
    {
        const float ex = hx + side * 7;
        if (! awake || blink) { juce::Path e; e.startNewSubPath (ex - 3.5f, hy - 3); e.quadraticTo (ex, hy, ex + 3.5f, hy - 3); g.setColour (ink); g.strokePath (e, PathStrokeType (1.8f)); }
        else
        {   // watching something go round
            const float big = 4 + 1.8f * up; inked (g, oval (ex, hy - 3, big, big), juce::Colours::white, 1.5f); const float a = now.angle; g.setColour (ink); const float p = up > 0 ? 1.6f : 2.4f; g.fillEllipse (Rectangle<float> (2 * p, 2 * p).withCentre ({ ex + 1.5f * std::sin (a), hy - 2 - 1.2f * std::cos (a) }));
        }
    }
    g.setColour (pink); g.fillEllipse (hx - 2, hy + 1.5f, 4, 3); g.setColour (ink); if (up > 0) g.drawEllipse (hx - 2.5f, hy + 5, 5, 4.5f, 1.6f); else { juce::Path m; m.startNewSubPath (hx - 4, hy + 5); m.quadraticTo (hx - 2, hy + 7.5f, hx, hy + 4.5f); m.quadraticTo (hx + 2, hy + 7.5f, hx + 4, hy + 5); g.strokePath (m, PathStrokeType (1.5f)); }
    if (! awake) { g.setFont (font (13, true)); for (int i = 0; i < 3; ++i) { const float u = std::fmod (t * 0.35f + (float) i / 3, 1.0f); g.setColour (ink.withAlpha (std::sin (u * wash::kPi))); g.drawText ("z", Rectangle<float> (hx - 26 - 10 * u + 3 * std::sin (u * 8), hy - 28 - 24 * u, 14, 14), juce::Justification::centred); } }
}

void LaundryScene::drawBoot (juce::Graphics& g) const
{
    const float swing = bootAt; juce::Graphics::ScopedSaveState save (g); g.setColour (ink.withAlpha (0.2f)); g.fillEllipse (4, 691, 58, 10);
    g.addTransform (T::rotation (-0.35f * swing, 20, 620).translated (10 * swing, -8 * swing)); const bool over = hover.first == Part::boot;
    juce::Path b; b.startNewSubPath (8, 622); b.lineTo (35, 622); b.lineTo (36, 662); b.cubicTo (48, 664, 60, 670, 60, 686); b.lineTo (8, 686); b.closeSubPath(); inked (g, b.createPathWithRoundedCorners (4), over ? C (0xff3fae7c) : C (0xff2c8a5f)); inked (g, box (6, 684, 56, 8, 2), ink, 1); inked (g, box (6, 618, 31, 10, 3), mustard, 2);
}

// ---- the machine
void LaundryScene::drawMachine (juce::Graphics& g) const
{
    g.setColour (ink.withAlpha (0.22f)); g.fillEllipse (40, 684, 474, 26);
    juce::Graphics::ScopedSaveState save (g); g.addTransform (T::rotation (now.shakeX * 0.05f, kCx, 690).translated (shake()));
    for (float x : { 82.0f, 440.0f }) inked (g, box (x, 684, 32, 13, 3), ink, 1);
    inked (g, box (56, 170, 440, 518, 18), enamel, 3.4f); { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (box (56, 170, 440, 518, 18)); g.setColour (enamelShade); g.fillRect (478, 170, 18, 518); g.fillRect (56, 672, 440, 16); }
    g.setColour (ink); g.strokePath (box (56, 170, 440, 518, 18), PathStrokeType (3.4f));
    g.setColour (ink); g.fillRect (57, 256, 438, 3);
    // the filter you are supposed to clean
    inked (g, box (424, 634, 50, 28, 5), enamelShade, 2); g.setColour (ink); g.fillRect (440, 646, 18, 3); g.setFont (font (12, true)); g.setColour (red); g.drawText ("AMFAS", Rectangle<float> (76, 650, 60, 16), juce::Justification::centredLeft);
    drawFascia (g);

    const Point<float> c { kCx, kCy };
    inked (g, oval (c.x, c.y, 198, 198), chrome, 3.4f); arc (g, c, 189, -1.2f, 0.4f, 5, juce::Colours::white.withAlpha (0.8f)); inked (g, oval (c.x, c.y, 174, 174), enamel, 2.6f); inked (g, oval (c.x, c.y, 158, 158), ink, 2);
    inked (g, box (64, 428, 24, 68, 5), chromeDark, 2.4f); for (float y : { 440.0f, 484.0f }) { g.setColour (ink); g.fillEllipse (72, y - 3, 7, 7); }
    {   // handle, and its light
        juce::Graphics::ScopedSaveState s (g); g.addTransform (T::rotation (0.16f * (1 - handleAt), 462, 420)); const bool over = hover.first == Part::handle;
        inked (g, box (449, 420, 25, 84, 9), over ? C (0xfff06a53) : red, 2.6f); const bool locked = handleAt > 0.5f; juce::Path shackle; shackle.addCentredArc (461.5f, 455, 5, 7, 0, locked ? -wash::kPi / 2 : -wash::kPi / 2 + 0.7f, wash::kPi / 2, true); g.setColour (cream); g.strokePath (shackle, PathStrokeType (2.6f)); g.fillRoundedRectangle (454, 456, 15, 12, 2);
    }
    { juce::Graphics::ScopedSaveState s (g); g.addTransform (T::translation (c)); drawInside (g); }
    // glass
    arc (g, c, 137, -1.35f, -0.62f, 11, juce::Colours::white.withAlpha (0.42f)); arc (g, c, 137, -0.45f, -0.32f, 11, juce::Colours::white.withAlpha (0.42f)); arc (g, c, 143, 1.9f, 2.5f, 4, juce::Colours::white.withAlpha (0.22f));
    drawPeg (g);
}

void LaundryScene::drawInside (juce::Graphics& g) const
{
    juce::Graphics::ScopedSaveState save (g); juce::Path hole; hole.addEllipse (-156, -156, 312, 312); g.reduceClipRegion (hole); g.setColour (drumDark); g.fillAll();
    const float perFrame = std::abs (now.omega) / 45, blur = juce::jlimit (0.0f, 1.0f, (perFrame - 0.12f) * 4);
    for (int ring = 0; ring < 5; ++ring)
    {
        const float r = 24 + 28 * (float) ring; const int n = 5 + ring * 6;
        if (blur > 0) { g.setColour (ink.withAlpha (0.35f * blur)); g.drawEllipse (-r, -r, 2 * r, 2 * r, 5); }
        if (blur < 1) { g.setColour (ink.withAlpha (0.55f * (1 - blur))); for (int i = 0; i < n; ++i) { const float a = now.angle + wash::kTwoPi * (float) i / (float) n; g.fillEllipse (Rectangle<float> (6, 6).withCentre ({ r * std::sin (a), -r * std::cos (a) })); } }
    }
    for (int p = 0; p < wash::kPaddles; ++p)
    {
        juce::Path f; f.startNewSubPath (-34, -160); f.cubicTo (-22, -150, -16, -121, 0, -119); f.cubicTo (16, -121, 22, -150, 34, -160); f.closeSubPath(); f.applyTransform (T::rotation (now.angle + wash::kTwoPi * (float) p / wash::kPaddles)); inked (g, f, chrome, 2.4f);
    }
    const float level = juce::jlimit (0.0f, 1.0f, now.water), y0 = (1 - 2 * level) * kDrum, thick = 1 - std::sqrt (std::max (0.0f, 1 - level)), t = (float) clock, busy = juce::jlimit (1.0f, 7.0f, 1.5f + std::abs (now.omega) * 0.7f);
    juce::Path flat, round; const bool wetEnough = level > 0.004f;
    const float tilt = juce::jlimit (-0.35f, 0.35f, -now.omega * 0.045f) * (1 - now.flung);
    const auto surfaceAt = [&] (float x) { return y0 + tilt * x + busy * std::sin (x * 0.045f + t * 4.1f) + busy * 0.6f * std::sin (x * 0.021f - t * 2.7f); };
    if (wetEnough) { flat.startNewSubPath (-160, 170); for (float x = -160; x <= 160; x += 8) flat.lineTo (x, surfaceAt (x)); flat.lineTo (160, 170); flat.closeSubPath(); round.addEllipse (-160, -160, 320, 320); const float in = kDrum * (1 - thick); round.addEllipse (-in, -in, 2 * in, 2 * in); round.setUsingNonZeroWinding (false); }
    const auto pour = [&] (C c, float alpha) { if (! wetEnough) return; if (now.flung < 0.98f) { g.setColour (c.withAlpha (alpha * (1 - now.flung))); g.fillPath (flat); } if (now.flung > 0.02f) { g.setColour (c.withAlpha (alpha * now.flung)); g.fillPath (round); } };
    pour (waterDeep, 0.75f);
    const auto pocket = (wash::Pocket) juce::roundToInt (proc.value ("pocket"));
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < wash::kMaxBodies; ++i)
        {
            const auto& b = now.body[(size_t) i]; if (! b.live || (b.glow > 0.35f) != (pass == 1) || (! b.garment && pocket == wash::Pocket::duck)) continue;
            if (! b.garment) { drawThing (g, b, pocket); continue; }
            const float out = std::atan2 (b.x, -b.y); const auto sq = T::rotation (-out).scaled (1 + 0.16f * now.flung, 1 - 0.34f * now.flung).rotated (out); auto s = b; const bool over = (hover.first == Part::garment && hover.second == i) || (grab.first == Part::garment && grab.second == i); if (over) s.glow = juce::jmax (s.glow, 0.6f);
            drawGarment (g, { b.x * kDrum, b.y * kDrum }, b.r * kDrum * 1.28f * (1 + 0.06f * b.size), b.angle, s, sq);
        }
    pour (water, 0.36f);
    if (pocket == wash::Pocket::duck) if (const auto& b = now.body[wash::kMaxGarments]; b.live && ! b.garment) drawThing (g, b, pocket);   // always on top
    if (wetEnough && now.flung < 0.9f) { juce::Path edge; for (float x = -160; x <= 160; x += 8) { if (x < -159) edge.startNewSubPath (x, surfaceAt (x)); else edge.lineTo (x, surfaceAt (x)); } g.setColour (juce::Colours::white.withAlpha (0.8f * (1 - now.flung))); g.strokePath (edge, PathStrokeType (2.4f)); }
    // foam sits on the water, or on the bottom if there is none
    const int blobs = juce::roundToInt (juce::jlimit (0.0f, 1.0f, now.foam * 1.6f) * 26);
    for (int i = 0; i < blobs; ++i)
    {
        const float u = (float) ((i * 11) % 26) / 25, wob = std::sin (t * 1.7f + (float) i * 1.9f), r = 9 + 11 * (float) ((i * 7) % 5) / 4 * (0.5f + now.foam); Point<float> p;
        { const float x = -148 + 296 * u, y = juce::jmin (surfaceAt (x), std::sqrt (juce::jmax (0.0f, 150.0f * 150.0f - x * x)) - 4) - r * 0.35f + 2 * wob; const float a = now.angle * 0.6f + wash::kTwoPi * u, in = kDrum * (1 - thick) - r * 0.4f; p = Point<float> (x, y) * (1 - now.flung) + Point<float> (in * std::sin (a), -in * std::cos (a)) * now.flung; }
        g.setColour (juce::Colours::white.withAlpha (0.93f)); g.fillEllipse (Rectangle<float> (2 * r, 2 * r).withCentre (p)); g.setColour (water.withAlpha (0.55f)); juce::Path a; a.addCentredArc (p.x, p.y, r * 0.65f, r * 0.65f, 0, 1.6f, 3.0f, true); g.strokePath (a, PathStrokeType (1.8f));
    }
    for (const auto& b : now.bubble)
        if (b.live) { const float r = b.r * kDrum * 1.25f; const auto e = Rectangle<float> (2 * r, 2 * r).withCentre ({ b.x * kDrum, b.y * kDrum }); g.setColour (juce::Colours::white.withAlpha (0.25f)); g.fillEllipse (e); g.setColour (juce::Colours::white.withAlpha (0.95f)); g.drawEllipse (e, 1.8f); g.fillEllipse (e.getX() + r * 0.45f, e.getY() + r * 0.4f, r * 0.45f, r * 0.45f); }
}

void LaundryScene::drawPeg (juce::Graphics& g) const
{
    const float a = juce::degreesToRadians (proc.value ("peg")); const bool over = hover.first == Part::peg || grab.first == Part::peg;
    juce::Graphics::ScopedSaveState save (g); g.addTransform (T::rotation (a).translated (kCx, kCy));
    if (now.pegGlow > 0.03f) { g.setColour (mustard.withAlpha (now.pegGlow * 0.75f)); g.fillEllipse (Rectangle<float> (52, 52).withCentre ({ 0, -166 })); }
    for (float side : { -1.0f, 1.0f }) { auto p = box (side < 0 ? -8.0f : 0.5f, -194, 7.5f, 48, 2.5f); p.applyTransform (T::rotation (side * (0.05f + 0.10f * now.pegGlow), 0, -176)); inked (g, p, over ? C (0xfff7c98e) : C (0xffe0a96a), 2); }
    juce::Path s; s.addEllipse (-7, -182, 14, 8); g.setColour (ink); g.strokePath (s, PathStrokeType (2.4f));
}

juce::String LaundryScene::words() const
{
    if (now.paused) return "Waiting for the song to start";
    if (now.garments == 0) return proc.value ("door") > 0.5f ? "Locked with nothing in it. Oh dear" : "Empty. Play something into it";
    if (now.phase >= 0) return now.phase < 0.125f ? "Filling" : now.phase < 0.5f ? "Washing" : now.phase < 0.75f ? "Rinsing" : now.phase < 0.97f ? "Spinning" : "Finished!";
    if (alarm > 0.75f) return "Load is unbalanced";
    if (now.gees > 6) return "It has stuck to the wall";
    return juce::String (now.garments) + (now.garments == 1 ? " thing" : " things") + " in the wash";
}
void LaundryScene::drawFascia (juce::Graphics& g) const
{
    // the drawer, with as much powder in it as SUDS says
    inked (g, box (72, 184, 104, 58, 7), enamelShade, 2.4f); inked (g, box (80, 191, 88, 22, 4), juce::Colours::white, 2); { const float n = proc.value ("suds") * 0.01f; if (n > 0.01f) { g.setColour (C (0xffbfe3f2)); g.fillRoundedRectangle (82, 193, 84 * n, 18, 3); g.setColour (water); for (int i = 0; i < juce::roundToInt (n * 16); ++i) g.fillEllipse (85 + 78 * n * (float) ((i * 7) % 16) / 16, 195.0f + (float) ((i * 5) % 4) * 3.6f, 2.6f, 2.6f); } }
    inked (g, box (98, 222, 52, 10, 5), chrome, 2);
    // the display
    inked (g, box (190, 184, 196, 58, 7), ink, 2.4f); const C glow (0xffffc65a);
    const auto& p = wash::programmes()[(size_t) juce::jlimit (0, wash::kProgrammes - 1, juce::roundToInt (proc.value ("programme")))];
    g.setColour (glow); g.setFont (font (17, true)); g.drawText (juce::String (p.name).toUpperCase(), Rectangle<float> (200, 188, 126, 21), juce::Justification::centredLeft);
    g.setFont (font (14, true)); g.drawText (juce::String (juce::roundToInt (std::abs (now.rpm))) + " rpm", Rectangle<float> (310, 188, 68, 21), juce::Justification::centredRight);
    g.setColour (glow.withAlpha (0.85f)); g.setFont (font (12.5f)); g.drawText (words(), Rectangle<float> (200, 208, 180, 17), juce::Justification::centredLeft);
    if (now.phase >= 0) { g.setColour (glow.withAlpha (0.25f)); g.fillRoundedRectangle (200, 229, 176, 5, 2.5f); g.setColour (glow); g.fillRoundedRectangle (200, 229, juce::jmax (5.0f, 176 * now.phase), 5, 2.5f); }
    else for (int i = 0; i < 22; ++i) { const float v = std::pow (juce::jlimit (0.0f, 1.0f, now.out), 0.6f) * 22; g.setColour (i < v ? (i > 18 ? red : glow) : glow.withAlpha (0.2f)); g.fillRect (200.0f + 8 * (float) i, 229.0f, 6.0f, 5.0f); }
    // the dial
    const Point<float> c { 438, 213 }; const int at = juce::roundToInt (proc.value ("programme")); const bool over = hover.first == Part::dial || grab.first == Part::dial;
    for (int i = 0; i < wash::kProgrammes; ++i) { const float a = wash::kTwoPi * (float) i / wash::kProgrammes; g.setColour (i == at ? red : ink); const float r = i == at ? 4.0f : 2.0f; g.fillEllipse (Rectangle<float> (2 * r, 2 * r).withCentre (c.getPointOnCircumference (37, a))); }
    inked (g, oval (c.x, c.y, 30, 30), over ? juce::Colours::white : chrome, 2.6f); inked (g, oval (c.x, c.y, 21, 21), enamel, 2); { auto h = box (-5, -27, 10, 40, 5); h.applyTransform (T::rotation (wash::kTwoPi * (float) at / wash::kProgrammes).translated (c)); inked (g, h, red, 2); }
}

void LaundryScene::drawTop (juce::Graphics& g) const   // what is kept on top of the machine
{
    juce::Graphics::ScopedSaveState save (g); g.addTransform (T::translation (shake().x * 1.15f, shake().y * 1.2f));
    inked (g, box (76, 114, 46, 57, 3), red, 2.4f); g.setColour (mustard); juce::Path star; star.addStar ({ 99, 143 }, 11, 11, 20, 0.2f); g.fillPath (star); g.setColour (ink); g.strokePath (star, PathStrokeType (1.6f)); g.setFont (font (11, true)); g.drawText ("SUDS", Rectangle<float> (76, 135, 46, 16), juce::Justification::centred);
    const float n = proc.value ("softener") * 0.01f; auto bottle = box (134, 126, 30, 45, 7); inked (g, bottle, juce::Colours::white, 2.4f); { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (bottle); g.setColour (C (0xfff28fa8)); g.fillRect (134.0f, 171 - 45 * n, 30.0f, 45 * n); } g.setColour (ink); g.strokePath (bottle, PathStrokeType (2.4f)); inked (g, box (141, 115, 16, 12, 3), dye (4), 2.2f);
}

void LaundryScene::paint (juce::Graphics& g) { drawRoom (g); drawLine (g); drawTop (g); drawMachine (g); drawCat (g); drawBoot (g); }

// ---- hands
std::pair<LaundryScene::Part, int> LaundryScene::partAt (Point<float> p) const
{
    for (int i = 0; i < wash::kLine; ++i) if (now.line[(size_t) i].live && Rectangle<float> (50, 62).withCentre (onLine (i) + Point<float> (0, 27)).contains (p)) return { Part::line, i };
    if (Rectangle<float> (0, 612, 60, 90).contains (p)) return { Part::boot, 0 };
    const auto q = p - shake(); const auto d = p - centre(); const float r = d.getDistanceFromOrigin(), peg = juce::degreesToRadians (proc.value ("peg"));
    if (d.getDistanceFrom ({ 170 * std::sin (peg), -170 * std::cos (peg) }) < 24) return { Part::peg, 0 };
    if (Rectangle<float> (444, 414, 34, 96).contains (q)) return { Part::handle, 0 };
    if (q.getDistanceFrom ({ 438, 213 }) < 42) return { Part::dial, 0 };
    if (r < 156)
    {
        int best = -1; float near = 1e9f; for (int i = 0; i < wash::kMaxBodies; ++i) if (const auto& b = now.body[(size_t) i]; b.live) { const float e = d.getDistanceFrom ({ b.x * kDrum, b.y * kDrum }) / (b.r * kDrum * 1.15f); if (e < 1 && e < near) { near = e; best = i; } }
        return best >= 0 ? std::pair { Part::garment, best } : std::pair { Part::glass, 0 };
    }
    if (Rectangle<float> (370, 104, 104, 66).contains (q)) return { Part::cat, 0 };
    return { Part::none, 0 };
}
juce::String LaundryScene::getTooltip()
{
    switch (hover.first)
    {
        case Part::garment: return "A piece of your sound. Drag it, fling it, drop it: it plays when it lands. Bass is heavy, treble is light.";
        case Part::peg:     return "Things stuck to the wall play as they pass this peg. Drag it round. At the top, only a fast drum gets anything up here.";
        case Part::glass:   return "Drag up or down for more or less water. Clothes under water are muffled and slow to fall.";
        case Part::handle:  return "Locks the door. Nothing goes in or out, and what is in there goes round for ever. Saved with your song.";
        case Part::dial:    return "The programme. Drag, or pick one on the right.";
        case Part::boot:    return "Kick it. Everything flies up, and comes down again.";
        case Part::line:    return "This came out of the machine. Click to throw it back in.";
        case Part::cat:     return "She likes the warmth, and the slow programmes.";
        case Part::none: default: return {};
    }
}
void LaundryScene::set (const char* id, float plain)
{
    auto* p = proc.apvts.getParameter (id); if (gesture != p) { if (gesture) gesture->endChangeGesture(); gesture = p; p->beginChangeGesture(); }
    p->setValueNotifyingHost (p->convertTo0to1 (plain));
}
void LaundryScene::toggleDoor() { proc.setParameter ("door", proc.value ("door") > 0.5f ? 0.0f : 1.0f); }
void LaundryScene::mouseMove (const juce::MouseEvent& e) { hover = partAt (e.position); setMouseCursor (hover.first == Part::none || hover.first == Part::cat ? juce::MouseCursor::NormalCursor : hover.first == Part::garment || hover.first == Part::peg ? juce::MouseCursor::DraggingHandCursor : hover.first == Part::glass ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::PointingHandCursor); }
void LaundryScene::mouseExit (const juce::MouseEvent&) { hover = { Part::none, 0 }; }
void LaundryScene::mouseDown (const juce::MouseEvent& e)
{
    grab = partAt (e.position); grabAt = e.position; const auto d = (e.position - centre()) / kDrum;
    switch (grab.first)
    {
        case Part::garment: proc.engine.heldX = d.x; proc.engine.heldY = d.y; proc.engine.held = grab.second; break;
        case Part::line:    proc.engine.throwBack = grab.second; break;
        case Part::boot:    set ("kick", 1); break;
        case Part::handle:  toggleDoor(); break;
        case Part::glass:   grabValue = proc.value ("water"); break;
        case Part::dial:    grabValue = proc.value ("programme"); break;
        case Part::none: case Part::peg: case Part::cat: default: break;
    }
}
void LaundryScene::mouseDrag (const juce::MouseEvent& e)
{
    const auto d = (e.position - centre()) / kDrum;
    switch (grab.first)
    {
        case Part::garment: proc.engine.heldX = d.x; proc.engine.heldY = d.y; break;
        case Part::peg:     { float a = juce::radiansToDegrees (std::atan2 (d.x, -d.y)); if (a < 0) a += 360; if (e.mods.isShiftDown()) a = std::fmod (std::round (a / 15) * 15, 360.0f); set ("peg", a); break; }
        case Part::glass:   set ("water", juce::jlimit (0.0f, 100.0f, grabValue + (grabAt.y - e.position.y) / 3.0f)); break;
        case Part::dial:    { const int n = wash::kProgrammes, v = (juce::roundToInt (grabValue) + juce::roundToInt ((grabAt.y - e.position.y + e.position.x - grabAt.x) / 14) % n + n) % n; if (v != juce::roundToInt (proc.value ("programme"))) set ("programme", (float) v); break; }
        case Part::none: case Part::boot: case Part::handle: case Part::line: case Part::cat: default: break;
    }
}
void LaundryScene::mouseUp (const juce::MouseEvent& e)
{
    proc.engine.held = -1; if (grab.first == Part::boot) set ("kick", 0);
    if (grab.first == Part::dial && e.getDistanceFromDragStart() < 3) proc.setParameter ("programme", (float) ((juce::roundToInt (proc.value ("programme")) + 1) % wash::kProgrammes));
    if (gesture) { gesture->endChangeGesture(); gesture = nullptr; }
    grab = { Part::none, 0 }; hover = partAt (e.position);
}
void LaundryScene::mouseDoubleClick (const juce::MouseEvent& e) { if (partAt (e.position).first == Part::peg) proc.setParameter ("peg", 0); }

// ---- one little picture for each programme
void LaundryScene::drawIcon (juce::Graphics& g, Rectangle<float> area, int which, C c)
{
    juce::Graphics::ScopedSaveState save (g); const float z = juce::jmin (area.getWidth(), area.getHeight()) / 40; g.addTransform (T::scale (z).translated (area.getCentre())); const PathStrokeType line (2.6f, PathStrokeType::curved, PathStrokeType::rounded); juce::Path p;
    const auto wearing = [&] (int kind, int colour, float x, float y, float size, float angle) { wash::Picture::Thing t; t.kind = kind; t.colour = colour; drawGarment (g, { x, y }, size, angle, t); };
    const auto stroke = [&] (C col) { g.setColour (col); g.strokePath (p, line); p.clear(); };
    switch (which)
    {
        case 0:  wearing (wash::tee, 0, 0, 0, 17, -0.12f); break;
        case 1:  wearing (wash::sock, 2, -9, 1, 14, -0.2f); wearing (wash::sock, 3, 10, 1, 14, 0.25f); p.startNewSubPath (2, -17); p.lineTo (-3, -5); p.lineTo (3, -6); p.lineTo (-1, 6); g.setColour (ink); g.strokePath (p, PathStrokeType (5.5f, PathStrokeType::curved, PathStrokeType::rounded)); stroke (mustard); break;
        case 2:  inked (g, oval (0, 0, 15, 15), dye (3), 2.4f); { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (oval (0, 0, 14, 14)); g.setColour (ink); for (int i = -2; i < 3; ++i) { g.drawEllipse (-22.0f + 5 * (float) i, -9.0f + 5 * (float) i, 32, 32, 1.5f); g.drawEllipse (-6.0f + 5 * (float) i, -26.0f - 4 * (float) i, 34, 34, 1.3f); } } p.startNewSubPath (11, 10); p.cubicTo (20, 18, 8, 20, 19, 13); stroke (c); break;
        case 3:  { juce::Path f; f.startNewSubPath (-13, 17); f.cubicTo (-16, -2, 0, -18, 16, -17); f.cubicTo (17, -2, 6, 14, -9, 11); f.closeSubPath(); inked (g, f, juce::Colours::white, 2.4f); p.startNewSubPath (-13, 17); p.quadraticTo (-2, 2, 11, -12); p.startNewSubPath (-4, 6); p.lineTo (4, 6); p.startNewSubPath (0, 1); p.lineTo (-1, -7); p.startNewSubPath (5, -4); p.lineTo (12, -5); g.setColour (ink); g.strokePath (p, PathStrokeType (1.7f, PathStrokeType::curved, PathStrokeType::rounded)); break; }
        case 4:  { juce::Path t; t.startNewSubPath (-18, -8); t.lineTo (-13, 14); t.lineTo (13, 14); t.lineTo (18, -8); t.closeSubPath(); inked (g, t, cream, 2.4f); juce::Path w; w.startNewSubPath (-16, -2); w.quadraticTo (-9, -9, -3, -2); w.quadraticTo (4, 5, 9, -2); w.lineTo (16, -3); w.lineTo (12.5f, 12.5f); w.lineTo (-12.5f, 12.5f); w.closeSubPath(); g.setColour (water); g.fillPath (w); g.setColour (ink); g.strokePath (t, PathStrokeType (2.4f, PathStrokeType::curved)); for (float x : { -6.0f, 5.0f }) inked (g, oval (x, x < 0 ? -15.0f : -13.0f, 3, 3), juce::Colours::white, 1.5f); break; }
        case 5:  { juce::Path l; l.startNewSubPath (-14, 13); l.cubicTo (-18, -10, 2, -18, 17, -15); l.cubicTo (18, 4, 6, 18, -14, 13); l.closeSubPath(); inked (g, l, dye (5), 2.4f); p.startNewSubPath (-17, 17); p.quadraticTo (-4, 4, 9, -8); g.setColour (ink); g.strokePath (p, PathStrokeType (2.0f)); break; }
        case 6:  inked (g, box (-4, -20, 8, 6, 1), chrome, 2); inked (g, oval (0, 2, 16, 16), juce::Colours::white, 2.4f); g.setColour (red); { juce::Path w; w.addPieSegment (-12, -10, 24, 24, 0, wash::kPi / 2, 0); g.fillPath (w); } g.setColour (ink); g.drawLine (0, 2, 0, -9, 2.4f); g.drawLine (0, 2, 10, 2, 2.4f); break;
        case 7:  { juce::Path f; f.startNewSubPath (0, -19); f.cubicTo (3, -8, 15, -4, 13, 8); f.cubicTo (12, 20, -12, 20, -13, 8); f.cubicTo (-14, 1, -7, -2, -7, -9); f.cubicTo (-3, -8, 0, -12, 0, -19); f.closeSubPath(); inked (g, f, red, 2.4f); juce::Path i; i.startNewSubPath (1, -3); i.cubicTo (3, 3, 8, 5, 6, 11); i.cubicTo (4, 17, -6, 17, -6, 10); i.cubicTo (-6, 5, 0, 3, 1, -3); i.closeSubPath(); g.setColour (mustard); g.fillPath (i); break; }
        case 8:  for (auto [x, y, s] : { std::array<float, 3> { -9, -3, 1.0f }, { 8, -8, 0.75f }, { 7, 10, 0.9f } }) { juce::Path d; d.startNewSubPath (0, -11); d.cubicTo (2, -5, 8, -1, 8, 4); d.cubicTo (8, 12, -8, 12, -8, 4); d.cubicTo (-8, -1, -2, -5, 0, -11); d.closeSubPath(); d.applyTransform (T::scale (s).translated (x, y)); inked (g, d, water, 2.2f); } break;
        case 9:  for (int i = 0; i <= 90; ++i) { const float a = (float) i / 90 * wash::kTwoPi * 2.4f, r = 1.5f + 15.5f * (float) i / 90; const Point<float> q { r * std::sin (a), -r * std::cos (a) }; if (i == 0) p.startNewSubPath (q); else p.lineTo (q); } g.setColour (ink); g.strokePath (p, PathStrokeType (6.6f, PathStrokeType::curved, PathStrokeType::rounded)); g.setColour (red); g.strokePath (p, PathStrokeType (3.2f, PathStrokeType::curved, PathStrokeType::rounded)); break;
        case 10: inked (g, box (-16, -16, 32, 32, 4), cream, 2.4f); inked (g, oval (0, 0, 12, 12), mustard, 2.2f); g.setColour (ink); for (float x : { -5.0f, 0.0f, 5.0f }) { juce::Path h; h.startNewSubPath (x, 6); h.cubicTo (x - 3, 2, x + 3, -2, x, -6); g.strokePath (h, PathStrokeType (1.8f, PathStrokeType::curved, PathStrokeType::rounded)); } break;
        default: { juce::Path t; t.addTriangle (0, -18, 19, 15, -19, 15); inked (g, t.createPathWithRoundedCorners (4), mustard, 2.6f); g.setColour (ink); g.fillRoundedRectangle (-2, -6, 4, 11, 2); g.fillEllipse (-2.3f, 7.5f, 4.6f, 4.6f); break; }
    }
}
