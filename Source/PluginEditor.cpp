#include "PluginEditor.h"
#include <BinaryData.h>

using namespace juce;

// ================================================================ look

void neonGlow (Graphics& g, Rectangle<float> r, float corner, float spread, float strength)
{
    constexpr int layers = 6;
    for (int i = layers; i > 0; --i)
    {
        const float grow = spread * (float) i / (float) layers;
        g.setColour (theme::neon.withAlpha (0.085f * strength));
        g.fillRoundedRectangle (r.expanded (grow), corner + grow);
    }
}

// A raised metal key: vertical shading, a light top edge and a dark bottom one.
static void metalKey (Graphics& g, Rectangle<float> r, float corner, bool over, bool down, float alpha)
{
    g.setColour (Colours::black.withAlpha (0.55f * alpha));
    g.fillRoundedRectangle (r.translated (0, 1.5f), corner);
    auto top = (over ? theme::keyTop.brighter (0.25f) : theme::keyTop).withMultipliedAlpha (alpha), bottom = (over ? theme::key.brighter (0.15f) : theme::key).withMultipliedAlpha (alpha);
    if (down) std::swap (top, bottom);
    g.setGradientFill (ColourGradient (top, 0, r.getY(), bottom, 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, corner);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.24f * alpha), 0, r.getY(), Colours::white.withAlpha (0.03f * alpha), 0, r.getBottom(), false));
    g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);
}

DittyLook::DittyLook()
{
    medium = Typeface::createSystemTypefaceFor (BinaryData::ChakraPetchMedium_ttf, BinaryData::ChakraPetchMedium_ttfSize);
    bold   = Typeface::createSystemTypefaceFor (BinaryData::ChakraPetchBold_ttf, BinaryData::ChakraPetchBold_ttfSize);
    black  = Typeface::createSystemTypefaceFor (BinaryData::ZenDotsRegular_ttf, BinaryData::ZenDotsRegular_ttfSize);
    for (int id : { (int) ComboBox::textColourId, (int) PopupMenu::textColourId, (int) Slider::textBoxTextColourId, (int) Label::textColourId,
                    (int) TextEditor::textColourId, (int) TextEditor::highlightedTextColourId, (int) TooltipWindow::textColourId, (int) PopupMenu::highlightedTextColourId })
        setColour (id, theme::text);
    setColour (PopupMenu::backgroundColourId, Colour (0xff141417));
    setColour (PopupMenu::highlightedBackgroundColourId, theme::deep);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxHighlightColourId, theme::deep);
    setColour (TextEditor::backgroundColourId, theme::screen);
    setColour (TextEditor::highlightColourId, theme::deep);
    setColour (TextEditor::focusedOutlineColourId, theme::neon);
    setColour (CaretComponent::caretColourId, theme::neon);
    setColour (TooltipWindow::backgroundColourId, Colour (0xff141417));
    setColour (TooltipWindow::outlineColourId, theme::deep);
}

Font DittyLook::text (float size, bool b) const { return Font (FontOptions (b ? bold : medium).withHeight (size * 1.12f)); }
Font DittyLook::logo (float size) const         { return Font (FontOptions (black).withHeight (size)); }
Typeface::Ptr DittyLook::getTypefaceForFont (const Font& f)
{
    return f.getTypefaceName() == Font::getDefaultSansSerifFontName() ? (f.isBold() ? bold : medium) : LookAndFeel_V4::getTypefaceForFont (f);
}

void DittyLook::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    const auto style = b.getProperties()["style"].toString();
    const float alpha = b.isEnabled() ? 1.0f : 0.45f;
    auto r = b.getLocalBounds().toFloat().reduced (1.0f).withTrimmedBottom (1.0f);
    over = over && b.isEnabled();

    if (style == "action")
    {
        g.setGradientFill (ColourGradient (over ? Colour (0xffff3a52) : Colour (0xffe81f3a), 0, r.getY(), down ? Colour (0xff7d0a1c) : Colour (0xffa80f26), 0, r.getBottom(), false));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (theme::hot.withAlpha (0.75f));
        g.drawRoundedRectangle (r.reduced (0.75f), 4.0f, 1.5f);
    }
    else if (b.getToggleState())
    {
        g.setGradientFill (ColourGradient (theme::lit.brighter (over ? 0.25f : 0.1f), 0, r.getY(), Colour (0xff24060c), 0, r.getBottom(), false));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (theme::neon);
        g.drawRoundedRectangle (r.reduced (0.75f), 4.0f, 1.6f);
    }
    else
    {
        metalKey (g, r, 4.0f, over, down, alpha);
        if (style == "strong") { g.setColour (theme::neon.withAlpha (0.7f * alpha)); g.drawRoundedRectangle (r.reduced (0.75f), 4.0f, 1.4f); }
    }
    if (b.hasKeyboardFocus (true)) { g.setColour (theme::white); g.drawRoundedRectangle (r.reduced (3.0f), 2.5f, 1.2f); }
}

void DittyLook::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    const auto style = b.getProperties()["style"].toString();
    g.setColour ((b.getToggleState() || style == "action" ? theme::white : theme::text).withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.42f));
    g.setFont (text (style == "action" ? 22.0f : 14.2f, style.isNotEmpty() || b.getToggleState()));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 0), Justification::centred, 1, 0.8f);
}

void DittyLook::drawComboBox (Graphics& g, int w, int h, bool down, int, int, int, int, ComboBox& c)
{
    auto r = Rectangle<int> (w, h).toFloat().reduced (1.0f).withTrimmedBottom (1.0f);
    metalKey (g, r, 4.0f, c.isMouseOver (true), down, 1.0f);
    if (c.hasKeyboardFocus (true)) { g.setColour (theme::white); g.drawRoundedRectangle (r.reduced (3.0f), 2.5f, 1.2f); }
    Path p;
    const float x = (float) w - 16, y = (float) h * 0.5f;
    p.startNewSubPath (x - 4, y - 2); p.lineTo (x, y + 3); p.lineTo (x + 4, y - 2);
    g.setColour (theme::neon);
    g.strokePath (p, PathStrokeType (2.0f));
}

void DittyLook::positionComboBoxText (ComboBox& c, Label& l)
{
    l.setBounds (6, 1, c.getWidth() - 30, c.getHeight() - 2);
    l.setFont (getComboBoxFont (c));
}

void DittyLook::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle style, Slider& s)
{
    if (style == Slider::LinearBar)
    {
        auto r = s.getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (theme::groove);
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (s.isMouseOver (true) ? theme::neon : theme::deep);
        g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.2f);
        return;
    }
    const float cy = (float) y + (float) h * 0.5f, left = (float) x, right = (float) (x + w);
    g.setColour (theme::groove);
    g.fillRoundedRectangle (left - 2, cy - 3.5f, right - left + 4, 7, 3.5f);
    g.setColour (Colours::white.withAlpha (0.10f));
    g.drawRoundedRectangle (left - 2, cy - 3.0f, right - left + 4, 7, 3.5f, 0.8f);
    if (const int stops = s.getProperties()["stops"]; stops > 1)
        for (int i = 0; i < stops; ++i)
        {
            const float sx = left + (right - left) * (float) i / (float) (stops - 1);
            g.setColour (sx <= pos + 1 ? theme::neon : theme::muted.withAlpha (0.6f));
            g.fillRect (sx - 0.75f, cy + 10, 1.5f, 5.0f);
        }
    if (pos > left + 1)
    {
        neonGlow (g, { left, cy - 1.5f, pos - left, 3 }, 1.5f, 6.0f, 0.9f);
        g.setColour (theme::neon);
        g.fillRoundedRectangle (left, cy - 1.5f, pos - left, 3, 1.5f);
    }
    // Machined knob with a lit centre
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillEllipse (pos - 9, cy - 7.5f, 18, 18);
    g.setGradientFill (ColourGradient (Colour (0xff85868e), 0, cy - 9, Colour (0xff232429), 0, cy + 9, false));
    g.fillEllipse (pos - 9, cy - 9, 18, 18);
    g.setColour (Colour (0xff141416));
    g.fillEllipse (pos - 6, cy - 6, 12, 12);
    g.setColour (s.hasKeyboardFocus (true) ? theme::white : theme::neon);
    g.fillEllipse (pos - 3, cy - 3, 6, 6);
}

// ================================================================ metal

// Seamless brushed steel: random grain smeared along one direction.
static Image brushedSteel (bool vertical, int seed)
{
    constexpr int size = 384, smear = 56;
    std::vector<float> grain ((size_t) (size * size));
    Random r (seed);
    for (int y = 0; y < size; ++y)
    {
        std::vector<float> raw ((size_t) size);
        for (auto& v : raw) v = r.nextFloat();
        const float line = r.nextFloat() * 0.35f;
        float sum = 0;
        for (int i = 0; i < smear; ++i) sum += raw[(size_t) i];
        for (int x = 0; x < size; ++x)
        {
            grain[(size_t) (y * size + x)] = (sum / smear - 0.5f) * 4.5f + line - 0.175f;
            sum += raw[(size_t) ((x + smear) % size)] - raw[(size_t) x];
        }
    }
    Image img (Image::ARGB, size, size, true, SoftwareImageType());
    Image::BitmapData px (img, Image::BitmapData::writeOnly);
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x)
        {
            const float v = jlimit (-1.0f, 1.0f, vertical ? grain[(size_t) (x * size + y)] : grain[(size_t) (y * size + x)]);
            px.setPixelColour (x, y, (v > 0 ? Colours::white : Colours::black).withAlpha (std::abs (v) * (v > 0 ? 0.16f : 0.5f)));
        }
    return img;
}

static void hexBolt (Graphics& g, float cx, float cy, float size, float angle)
{
    g.setColour (Colours::black.withAlpha (0.65f));
    g.fillEllipse (cx - size, cy - size + 1.5f, size * 2, size * 2);
    g.setGradientFill (ColourGradient (Colour (0xff8b8c94), cx - size, cy - size, Colour (0xff1d1e22), cx + size, cy + size, false));
    g.fillEllipse (cx - size, cy - size, size * 2, size * 2);
    Path hex;
    hex.addPolygon ({ cx, cy }, 6, size * 0.58f, angle);
    g.setGradientFill (ColourGradient (Colour (0xff030304), cx, cy - size * 0.6f, Colour (0xff2c2d32), cx, cy + size * 0.6f, false));
    g.fillPath (hex);
}

void DittyEditor::renderMetal (float pixelScale)
{
    static const Image across = brushedSteel (false, 7), down = brushedSteel (true, 21);
    metal = Image (Image::RGB, roundToInt ((float) getWidth() * pixelScale), roundToInt ((float) getHeight() * pixelScale), true, SoftwareImageType());
    Graphics g (metal);
    g.addTransform (AffineTransform::scale ((float) metal.getWidth() / (float) fullWidth, (float) metal.getHeight() / (float) fullHeight));
    const float w = (float) fullWidth, h = (float) fullHeight, t = (float) trim - 6;

    // Frame: four mitred bars, each brushed along its length and lit from above
    struct Bar { Point<float> a, b, c, d; Colour from, to; bool vertical; };
    const Bar edges[] { { { 0, 0 }, { w, 0 }, { w - t, t }, { t, t }, Colour (0xff62636b), Colour (0xff34353b), false },
                       { { 0, h }, { w, h }, { w - t, h - t }, { t, h - t }, Colour (0xff151518), Colour (0xff2f3036), false },
                       { { 0, 0 }, { 0, h }, { t, h - t }, { t, t }, Colour (0xff484950), Colour (0xff232428), true },
                       { { w, 0 }, { w, h }, { w - t, h - t }, { w - t, t }, Colour (0xff1b1c1f), Colour (0xff3a3b41), true } };
    for (auto& b : edges)
    {
        Path p;
        p.startNewSubPath (b.a); p.lineTo (b.b); p.lineTo (b.c); p.lineTo (b.d); p.closeSubPath();
        g.setGradientFill (b.vertical ? ColourGradient (b.from, b.a.x, 0, b.to, b.d.x, 0, false) : ColourGradient (b.from, 0, b.a.y, b.to, 0, b.d.y, false));
        g.fillPath (p);
        g.setTiledImageFill (b.vertical ? down : across, 0, 0, 1.0f);
        g.fillPath (p);
    }
    g.setColour (Colours::black.withAlpha (0.55f)); // the welded corners
    for (auto& l : { Line<float> (0, 0, t, t), Line<float> (w, 0, w - t, t), Line<float> (0, h, t, h - t), Line<float> (w, h, w - t, h - t) }) g.drawLine (l, 1.2f);
    g.setColour (Colours::white.withAlpha (0.28f));
    g.fillRect (0.0f, 0.0f, w, 1.0f);

    // Scratches and nicks on the frame
    Random r (99);
    for (int i = 0; i < 90; ++i)
    {
        const bool side = r.nextInt (3) == 0;
        const float x = side ? (r.nextBool() ? r.nextFloat() * t : w - r.nextFloat() * t) : r.nextFloat() * w, y = side ? r.nextFloat() * h : (r.nextBool() ? r.nextFloat() * t : h - r.nextFloat() * t);
        const float len = 3 + r.nextFloat() * 16, a = (r.nextFloat() - 0.5f) * 1.1f + (side ? MathConstants<float>::halfPi : 0.0f);
        g.setColour ((r.nextInt (3) == 0 ? Colours::black : Colours::white).withAlpha (0.05f + r.nextFloat() * 0.14f));
        g.drawLine (x, y, x + std::cos (a) * len, y + std::sin (a) * len, 0.7f);
    }

    // Recess, with neon light leaking out of the seam
    auto seam = Rectangle<float> (t, t, w - t * 2, h - t * 2);
    g.setColour (Colours::black);
    g.fillRect (seam);
    auto plate = seam.reduced (6);
    neonGlow (g, plate, 3.0f, 5.0f, 2.6f);
    g.setColour (theme::neon);
    g.drawRoundedRectangle (plate.expanded (1.5f), 4.0f, 1.6f);

    // Faceplate
    g.setGradientFill (ColourGradient (Colour (0xff1d1e21), 0, plate.getY(), Colour (0xff101012), 0, plate.getBottom(), false));
    g.fillRoundedRectangle (plate, 3.0f);
    g.setTiledImageFill (across, 0, 0, 0.5f);
    g.fillRoundedRectangle (plate, 3.0f);
    g.setGradientFill (ColourGradient (Colours::transparentBlack, w * 0.5f, h * 0.42f, Colours::black.withAlpha (0.55f), 0, h, true)); // darker towards the edges
    g.fillRoundedRectangle (plate, 3.0f);

    // Bolts and vent slots
    const float m = t * 0.5f;
    int turn = 0;
    for (float x : { m + 2, w * 0.25f, w * 0.75f, w - m - 2 }) for (float y : { m + 1, h - m - 1 }) hexBolt (g, x, y, 8.5f, 0.35f * (float) ++turn);
    for (float y : { h * 0.5f }) for (float x : { m, w - m }) hexBolt (g, x, y, 8.5f, 0.4f * (float) ++turn);
    for (int side = 0; side < 2; ++side)
        for (int i = -5; i <= 5; ++i)
        {
            Path slot;
            const float x = w * 0.5f + (float) i * 14, y = side == 0 ? 5.0f : h - t + 5;
            slot.startNewSubPath (x + 3, y); slot.lineTo (x + 9, y); slot.lineTo (x + 3, y + t - 10); slot.lineTo (x - 3, y + t - 10); slot.closeSubPath();
            g.setColour (Colours::black.withAlpha (0.9f)); g.fillPath (slot);
            g.setColour (theme::neon.withAlpha (0.5f));    g.strokePath (slot, PathStrokeType (0.8f));
        }
}

// ================================================================ piano roll

Rectangle<float> RollView::grid() const { return getLocalBounds().toFloat().withTrimmedLeft (38).withTrimmedTop (22).withTrimmedBottom (8).withTrimmedRight (8); }

void RollView::paint (Graphics& g)
{
    g.setColour (theme::screen);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 5.0f);
    g.setColour (theme::deep);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.75f), 5.0f, 1.5f);
    auto p = editor.proc.current().pattern;
    auto area = grid();

    if (p == nullptr || p->notes.empty())
    {
        g.setColour (theme::screenText);
        g.setFont (editor.look.text (18.0f));
        g.drawFittedText ("Pick a key and some traits, then press Generate.\nOr drop a MIDI file here to make variations of it.", getLocalBounds().reduced (30), Justification::centred, 3);
        return;
    }

    int lo = 127, hi = 0;
    for (auto& n : p->notes) { lo = jmin (lo, n.pitch); hi = jmax (hi, n.pitch); }
    lo -= 2; hi += 2;
    while (hi - lo < 16) { --lo; ++hi; }
    const float row = area.getHeight() / (float) (hi - lo + 1);
    auto yFor = [&] (int pitch) { return area.getY() + (float) (hi - pitch) * row; };
    auto xFor = [&] (double beat) { return area.getX() + (float) (beat / p->lengthBeats) * area.getWidth(); };

    g.setFont (editor.look.text (12.0f));
    for (int k = lo; k <= hi; ++k)
    {
        const int pc = k % 12;
        if (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10) { g.setColour (theme::screenLine.withAlpha (0.5f)); g.fillRect (area.getX(), yFor (k), area.getWidth(), row); }
        if (pc == 0)
        {
            g.setColour (theme::screenBeat);
            g.fillRect (area.getX(), yFor (k) + row - 0.5f, area.getWidth(), 1.0f);
            g.setColour (theme::screenText);
            g.drawText ("C" + String (k / 12 - 1), Rectangle<float> (4, yFor (k) + row * 0.5f - 8, 30, 16), Justification::centredRight);
        }
    }
    const int barCount = roundToInt (p->lengthBeats / p->beatsPerBar), every = barCount > 64 ? 16 : barCount > 32 ? 8 : barCount > 16 ? 4 : 1;
    if (barCount <= 32)
        for (double b = 0; b < p->lengthBeats; b += 1.0) { g.setColour (theme::screenLine); g.fillRect (xFor (b), area.getY(), 1.0f, area.getHeight()); }
    for (int b = 0; b < barCount; ++b)
    {
        const float x = xFor (b * p->beatsPerBar);
        g.setColour (theme::screenBeat);
        g.fillRect (x, area.getY() - (b % every == 0 ? 6.0f : 0.0f), 1.0f, area.getHeight() + (b % every == 0 ? 6.0f : 0.0f));
        if (b % every == 0) { g.setColour (theme::screenText); g.drawText (String (b + 1), Rectangle<float> (x + 4, area.getY() - 18, 40, 15), Justification::centredLeft); }
    }
    for (int i = 0; i < p->phraseCount(); ++i)
    {
        const bool answer = p->isResponse (i);
        const float x = xFor (i * p->phraseBeats), w = xFor (jmin (p->lengthBeats, (i + 1) * p->phraseBeats)) - x;
        if (answer) { g.setColour (theme::neon.withAlpha (0.09f)); g.fillRect (x, area.getY(), w, area.getHeight()); }
        g.setColour (theme::screenText);
        if (w > 90) g.drawText (answer ? "Response" : "Call", Rectangle<float> (x + 24, area.getY() - 18, w - 26, 15), Justification::centredLeft);
    }
    const bool glow = p->notes.size() < 600; // big imported files skip it to stay smooth
    for (auto& n : p->notes)
    {
        const float x = xFor (n.start), w = jmax (2.0f, xFor (n.start + n.length) - x - 1.0f);
        const bool active = playhead >= n.start && playhead < n.start + n.length;
        const Rectangle<float> bar (x, yFor (n.pitch) + 0.5f, w, jmax (2.0f, row - 1.0f));
        const float corner = jmin (2.5f, row * 0.3f), power = (float) n.velocity / 127.0f;
        if (glow || active) neonGlow (g, bar, corner, active ? 9.0f : 4.5f, active ? 1.6f : 0.5f + power * 0.6f);
        g.setColour (active ? theme::white : theme::neon.interpolatedWith (theme::screen, 0.45f * (1.0f - power)));
        g.fillRoundedRectangle (bar, corner);
        if (! active && bar.getHeight() > 4 && w > 4) // hot filament along the middle, like a neon tube
        {
            g.setColour (theme::hot.withAlpha (0.35f + 0.5f * power));
            g.fillRoundedRectangle (bar.reduced (1.5f, bar.getHeight() * 0.36f), 1.0f);
        }
    }
    if (playhead >= 0)
    {
        const Rectangle<float> line (xFor (playhead) - 1, area.getY() - 4, 2.0f, area.getHeight() + 4);
        neonGlow (g, line, 1.0f, 8.0f, 1.0f);
        g.setColour (theme::white);
        g.fillRect (line);
    }
}

void RollView::setPlayhead (double b) { if (std::abs (b - playhead) > 1.0e-4) { playhead = b; repaint(); } }
void RollView::mouseDrag (const MouseEvent& e) { if (e.getDistanceFromDragStart() > 6) editor.dragOut (*this); }
void DragTile::mouseDrag (const MouseEvent& e) { if (e.getDistanceFromDragStart() > 4) editor.dragOut (*this); }

void DragTile::paint (Graphics& g)
{
    const bool ready = editor.proc.current().pattern != nullptr;
    const float alpha = ready ? 1.0f : 0.4f;
    auto r = getLocalBounds().toFloat().reduced (1.0f).withTrimmedBottom (1.0f);
    g.setGradientFill (ColourGradient (isMouseOver() && ready ? Colour (0xff5e101e) : Colour (0xff35090f), 0, r.getY(), Colour (0xff12070a), 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (theme::neon.withAlpha (alpha));
    g.drawRoundedRectangle (r.reduced (1.0f), 4.0f, 2.0f);
    for (int c = 0; c < 2; ++c) for (int d = 0; d < 3; ++d) g.fillEllipse (14.0f + (float) c * 7, r.getCentreY() - 8.5f + (float) d * 7, 3, 3);
    g.setColour (theme::white.withAlpha (ready ? 1.0f : 0.45f));
    g.setFont (editor.look.text (17.0f, true));
    g.drawText ("Drag MIDI to your track", getLocalBounds().withTrimmedLeft (34).withTrimmedRight (8), Justification::centredLeft);
}

// ================================================================ arp steps

void ArpSteps::paint (Graphics& g)
{
    const auto s = proc.arpSteps();
    const int len = proc.arpLength();
    const float w = (float) getWidth() / (float) ditty::maxArpSteps, h = (float) getHeight(), unit = h / (float) ditty::maxArpValue;
    for (int i = 0; i < ditty::maxArpSteps; ++i)
    {
        Rectangle<float> r ((float) i * w + 1, 0, w - 2, h);
        const bool used = i < len;
        g.setColour (theme::screen.withAlpha (used ? 1.0f : 0.35f));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (theme::deep.withAlpha (used ? 1.0f : 0.35f));
        g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f);
        if (! used) continue;
        const int v = s[(size_t) i];
        if (v == 0) { g.setColour (theme::screenText); g.fillRect (r.getCentreX() - 4, h * 0.5f - 1, 8.0f, 2.0f); }
        else        { g.setColour (theme::neon); g.fillRoundedRectangle (r.getX() + 2, h - (float) v * unit + 1, r.getWidth() - 4, unit - 1, 1.5f);
                      g.setColour (theme::neon.withAlpha (0.25f)); g.fillRect (r.getX() + 2, h - (float) (v - 1) * unit, r.getWidth() - 4, (float) (v - 1) * unit); }
    }
}

void ArpSteps::edit (const MouseEvent& e)
{
    auto s = proc.arpSteps();
    const int i = jlimit (0, ditty::maxArpSteps - 1, e.x * ditty::maxArpSteps / jmax (1, getWidth()));
    if (i >= proc.arpLength()) return;
    // The bottom few pixels mean "rest"
    const float up = 1.0f - (float) e.y / (float) getHeight();
    const int v = up < 0.07f ? 0 : jlimit (1, ditty::maxArpValue, (int) std::ceil (up * (float) ditty::maxArpValue));
    if (s[(size_t) i] == v) return;
    s[(size_t) i] = v;
    proc.setArp (s, proc.arpLength());
    repaint();
}

// ================================================================ editor

DittyEditor::DittyEditor (DittyProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (canvas);

    auto add = [this] (Component& c, const String& tip) { canvas.addAndMakeVisible (c); if (auto* t = dynamic_cast<SettableTooltipClient*> (&c)) t->setTooltip (tip); };
    add (syncDaw, "Follow the project tempo"); add (syncManual, "Use your own tempo");
    add (generate, ""); add (surprise, "Pick random traits and generate"); add (clear, "Turn all traits off");
    add (previous, "Previous melody"); add (next, "Next melody"); add (play, ""); add (save, ""); add (load, "");
    add (vary, ""); add (follow, ""); add (callResponse, "Phrases come in pairs: a question that hangs, then an answer that resolves"); add (fewer, "Fewer steps"); add (more, "More steps");
    for (auto* s : { &bpm, &rate, &bars, &amount, &preview }) add (*s, "");
    bpm.setTooltip ("Drag, or double-click to type a tempo");
    for (auto* c : { &key, &scale, &octave }) add (*c, "");
    roll.setTitle ("Piano roll"); add (roll, ""); add (tile, ""); add (arp, "");

    generate.getProperties().set ("style", "action");
    vary.getProperties().set ("style", "strong");
    previous.setTitle ("Previous melody"); next.setTitle ("Next melody");
    fewer.setTitle ("Fewer arp steps"); more.setTitle ("More arp steps");
    bpm.setTitle ("Tempo"); rate.setTitle ("Note rate"); bars.setTitle ("Bars"); amount.setTitle ("Variation amount"); preview.setTitle ("Preview volume");
    key.setTitle ("Key"); scale.setTitle ("Scale"); octave.setTitle ("Octave");

    for (int i = 0; i < 12; ++i) key.addItem (ditty::keyName (i), i + 1);
    for (int i = 0; i < (int) ditty::scales().size(); ++i) scale.addItem (ditty::scales()[(size_t) i].name, i + 1);

    bpm.setSliderStyle (Slider::LinearBar);
    bpm.setColour (Slider::trackColourId, Colours::transparentBlack);
    rate.setSliderStyle (Slider::LinearHorizontal); rate.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
    bars.setSliderStyle (Slider::LinearHorizontal); bars.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
    amount.setSliderStyle (Slider::LinearHorizontal); amount.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
    preview.setSliderStyle (Slider::LinearHorizontal); preview.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
    rate.getProperties().set ("stops", (int) ditty::divisions().size());

    sliderLinks.add (new APVTS::SliderAttachment (p.params, "bpm", bpm));
    sliderLinks.add (new APVTS::SliderAttachment (p.params, "rate", rate));
    sliderLinks.add (new APVTS::SliderAttachment (p.params, "bars", bars));
    sliderLinks.add (new APVTS::SliderAttachment (p.params, "amount", amount));
    sliderLinks.add (new APVTS::SliderAttachment (p.params, "preview", preview));
    for (int o = -2; o <= 2; ++o) octave.addItem ((o > 0 ? "+" : "") + String (o), o + 3);
    comboLinks.add (new APVTS::ComboBoxAttachment (p.params, "key", key));
    comboLinks.add (new APVTS::ComboBoxAttachment (p.params, "scale", scale));
    comboLinks.add (new APVTS::ComboBoxAttachment (p.params, "octave", octave));
    follow.setClickingTogglesState (true);
    followLink = std::make_unique<APVTS::ButtonAttachment> (p.params, "follow", follow);
    callResponse.setClickingTogglesState (true);
    callLink = std::make_unique<APVTS::ButtonAttachment> (p.params, "callresponse", callResponse);
    bpm.setNumDecimalPlacesToDisplay (1);
    callResponse.onClick = follow.onClick = [this] { canvas.repaint(); };
    for (auto* s : { &rate, &bars, &amount }) s->onValueChange = [this] { canvas.repaint(); };

    auto setSync = [this] (bool on)
    {
        auto* sp = proc.params.getParameter ("sync");
        if (! on) // start from the tempo currently in use
        {
            auto* bp = proc.params.getParameter ("bpm");
            if (sp->getValue() > 0.5f) bp->setValueNotifyingHost (bp->convertTo0to1 ((float) proc.currentBpm()));
        }
        sp->setValueNotifyingHost (on ? 1.0f : 0.0f);
        refresh();
    };
    syncDaw.onClick = [setSync] { setSync (true); };
    syncManual.onClick = [setSync] { setSync (false); };

    for (int i = 0; i < ditty::numTraits; ++i)
    {
        auto* b = chips.add (new TextButton (ditty::traits()[(size_t) i].name));
        canvas.addAndMakeVisible (b);
        b->onClick = [this, i] { proc.toggleTrait (i); refresh(); };
    }
    fewer.onClick = [this] { proc.setArp (proc.arpSteps(), proc.arpLength() - 1); refresh(); };
    more.onClick  = [this] { proc.setArp (proc.arpSteps(), proc.arpLength() + 1); refresh(); };

    generate.onClick = [this] { proc.generate(); refresh(); };
    surprise.onClick = [this] { proc.surpriseTraits(); proc.generate(); refresh(); };
    clear.onClick    = [this] { for (int i = 0; i < ditty::numTraits; ++i) if ((proc.traitMask() >> i) & 1u) proc.toggleTrait (i); refresh(); };
    previous.onClick = [this] { proc.stepHistory (-1); refresh(); };
    next.onClick     = [this] { proc.stepHistory (1); refresh(); };
    vary.onClick     = [this] { proc.makeVariation(); refresh(); };
    play.onClick     = [this] { proc.auditioning = ! proc.auditioning; refresh(); };
    load.onClick     = [this]
    {
        chooser = std::make_unique<FileChooser> ("Load a MIDI file", File::getSpecialLocation (File::userDocumentsDirectory), "*.mid;*.midi");
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                              [this] (const FileChooser& c) { if (c.getResult().existsAsFile()) doImport (c.getResult()); });
    };
    save.onClick = [this]
    {
        chooser = std::make_unique<FileChooser> ("Save MIDI", File::getSpecialLocation (File::userDocumentsDirectory).getChildFile (proc.suggestedFileName()), "*.mid");
        chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                              [this] (const FileChooser& c)
                              {
                                  if (c.getResult() == File()) return;
                                  auto f = c.getResult().withFileExtension ("mid");
                                  say (proc.writeMidi (f) ? "Saved " + f.getFileName() + "." : "Couldn't save there. Try another folder.");
                              });
    };

    layoutCanvas();
    refresh();
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) fullWidth / fullHeight);
    setResizeLimits (fullWidth * 7 / 10, fullHeight * 7 / 10, fullWidth * 2, fullHeight * 2);
    setSize (fullWidth, fullHeight);
    setOpaque (true);
    startTimerHz (30);
}

DittyEditor::~DittyEditor() { setLookAndFeel (nullptr); }

void DittyEditor::paint (Graphics& g)
{
    const float pixels = jlimit (1.0f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (metal.getWidth() != roundToInt ((float) getWidth() * pixels) || metal.getHeight() != roundToInt ((float) getHeight() * pixels)) renderMetal (pixels);
    g.drawImage (metal, getLocalBounds().toFloat());
}

void DittyEditor::resized()
{
    canvas.setBounds (0, 0, baseWidth, baseHeight);
    canvas.setTransform (AffineTransform::translation ((float) trim, (float) trim).scaled ((float) getWidth() / (float) fullWidth, (float) getHeight() / (float) fullHeight));
}

void DittyEditor::paintOverChildren (Graphics& g)
{
    if (! fileOver) return;
    g.fillAll (theme::screen.withAlpha (0.86f));
    g.setColour (theme::neon);
    g.setFont (look.text (26.0f, true));
    g.drawText ("Drop to load this MIDI file", getLocalBounds(), Justification::centred);
}

// Row positions shared by layout and labels
namespace at { constexpr int setup = 58, traits = 134, roll = 379, make = 627, variation = 697, left = 16, right = 964; }

void DittyEditor::layoutCanvas()
{
    // Setup strip
    const int y = at::setup + 24;
    syncDaw.setBounds (16, y, 56, 32); syncManual.setBounds (74, y, 72, 32); bpm.setBounds (150, y, 70, 32);
    rate.setBounds (240, y, 226, 32);
    bars.setBounds (486, y, 140, 32);
    key.setBounds (646, y, 66, 32); scale.setBounds (718, y, 168, 32); octave.setBounds (892, y, 72, 32);

    // Trait chips, one row per group (motion is the widest)
    int row = at::traits;
    for (auto group : { ditty::Group::mood, ditty::Group::style, ditty::Group::core, ditty::Group::motion, ditty::Group::arp })
    {
        std::vector<int> ids;
        for (int i = 0; i < ditty::numTraits; ++i) if (ditty::traits()[(size_t) i].group == group) ids.push_back (i);
        const bool isArp = group == ditty::Group::arp;
        const int x0 = 84, gap = 5, h = isArp ? 44 : 36, w = isArp ? 126 : (at::right - x0 - gap * 9) / 10;
        for (int i = 0; i < (int) ids.size(); ++i) chips[ids[(size_t) i]]->setBounds (x0 + i * (w + gap), row, w, h);
        if (isArp)
        {
            const int x = x0 + 3 * (w + gap) + 8;
            arp.setBounds (x, row, 214, h);
            fewer.setBounds (x + 222, row, 30, h); more.setBounds (x + 256, row, 30, h);
            surprise.setBounds (at::right - 187, row, 118, h); clear.setBounds (at::right - 64, row, 64, h);
        }
        if (group == ditty::Group::style) callResponse.setBounds (at::right - 164, row, 164, h);
        row += h + 7;
    }
    roll.setBounds (at::left, at::roll, at::right - at::left, 236);

    // Make / take row
    const int m = at::make;
    generate.setBounds (16, m, 190, 54);
    play.setBounds (214, m, 84, 54);
    previous.setBounds (314, m, 36, 54); next.setBounds (438, m, 36, 54);
    tile.setBounds (at::right - 366, m, 246, 54); save.setBounds (at::right - 112, m, 112, 54);

    const int v = at::variation + 8;
    load.setBounds (16, v, 104, 38);
    amount.setBounds (318, v + 10, 168, 28);
    vary.setBounds (548, v, 150, 38);
    follow.setBounds (714, v, 118, 38);
    preview.setBounds (842, v + 10, 122, 28);
}

void DittyEditor::paintCanvas (Graphics& g)
{
    // Light spilling from everything that is switched on
    auto spill = [&] (Component& c, float spread, float strength) { if (c.isVisible()) neonGlow (g, c.getBounds().toFloat().reduced (1.0f), 4.0f, spread, strength); };
    for (auto* c : chips) if (c->getToggleState()) spill (*c, 9.0f, 1.0f);
    for (auto* b : { &syncDaw, &syncManual, &follow, &callResponse, &play }) if (b->getToggleState()) spill (*b, 9.0f, 1.0f);
    spill (generate, 14.0f, 1.3f);
    spill (roll, 8.0f, 0.55f);
    if (proc.current().pattern != nullptr) spill (tile, 10.0f, 0.9f);

    // Neon sign
    GlyphArrangement sign;
    sign.addLineOfText (look.logo (31.0f), "DITTY", 17.0f, 39.0f);
    Path letters;
    sign.createPath (letters);
    for (int i = 7; i > 0; --i)
    {
        g.setColour (theme::neon.withAlpha (0.075f));
        g.strokePath (letters, PathStrokeType ((float) i * 3.2f, PathStrokeType::curved, PathStrokeType::rounded));
    }
    g.setColour (theme::neon);
    g.strokePath (letters, PathStrokeType (1.6f, PathStrokeType::curved));
    g.setColour (Colour (0xffffe3e6));
    g.fillPath (letters);
    g.setColour (theme::muted);
    g.setFont (look.text (15.0f));
    g.drawFittedText (status, 210, 10, at::right - 210, 36, Justification::centredRight, 2, 0.85f);

    auto label = [&] (const String& s, int x, int y, int w, Justification j = Justification::centredLeft)
    { g.setColour (theme::muted); g.setFont (look.text (14.0f)); g.drawText (s, x, y, w, 18, j); };
    auto value = [&] (const String& s, int x, int y, int w)
    { g.setColour (theme::text); g.setFont (look.text (15.0f, true)); g.drawText (s, x, y, w, 18, Justification::centredRight); };

    const int y = at::setup + 2;
    label ("Tempo", 16, y, 80);
    if (seenSync)
    {
        g.setColour (theme::text); g.setFont (look.text (17.0f, true));
        g.drawText (String (proc.currentBpm(), 1), 152, y + 22, 68, 32, Justification::centred);
    }
    label ("Note rate", 246, y, 80);
    value (ditty::divisions()[(size_t) jlimit (0, (int) ditty::divisions().size() - 1, roundToInt (rate.getValue()))].name, 320, y, 140);
    label ("Bars", 492, y, 60);           value (String (roundToInt (bars.getValue())), 560, y, 60);
    label ("Key", 648, y, 60);            label ("Scale", 720, y, 100);     label ("Octave", 894, y, 70);

    const char* groups[] { "Mood", "Style", "Metalcore", "Motion", "Arpeggio" };
    for (int i = 0; i < 5; ++i) label (groups[i], 16, at::traits + i * 43 + (i == 4 ? 13 : 9), 68);

    g.setColour (theme::text);
    g.setFont (look.text (15.0f, true));
    g.drawFittedText (historyText, 352, at::make, 84, 54, Justification::centred, 2);

    g.setColour (Colours::black);
    g.fillRect (16, at::variation - 6, at::right - 16, 1);
    g.setColour (Colours::white.withAlpha (0.12f));
    g.fillRect (16, at::variation - 5, at::right - 16, 1);
    const int v = at::variation + 8;
    label ("Variation of", 130, v, 180);
    g.setColour (theme::text); g.setFont (look.text (15.0f, true));
    g.drawFittedText (variationSource, 130, v + 18, 180, 18, Justification::centredLeft, 1, 0.8f);
    g.drawText (String (roundToInt (amount.getValue())) + "%", 490, v, 50, 38, Justification::centredLeft);
    label ("Amount of change", 326, v - 6, 150);
    label ("Preview volume", 846, v - 6, 120);
}

void DittyEditor::refresh()
{
    seenVersion = proc.stateVersion();
    const auto e = proc.current();
    const auto mask = proc.traitMask();
    const bool have = e.pattern != nullptr;
    for (int i = 0; i < chips.size(); ++i) chips[i]->setToggleState (((mask >> i) & 1u) != 0, dontSendNotification);

    seenSync = *proc.params.getRawParameterValue ("sync") > 0.5f;
    syncDaw.setToggleState (seenSync, dontSendNotification);
    syncManual.setToggleState (! seenSync, dontSendNotification);
    bpm.setVisible (! seenSync);

    const bool customArp = ((mask >> ditty::ArpCustom) & 1u) != 0;
    arp.setVisible (customArp); fewer.setVisible (customArp); more.setVisible (customArp);
    fewer.setEnabled (proc.arpLength() > 2); more.setEnabled (proc.arpLength() < ditty::maxArpSteps);

    previous.setEnabled (proc.historyIndex() > 0);
    next.setEnabled (proc.historyIndex() + 1 < proc.historySize());
    vary.setEnabled (have); save.setEnabled (have); play.setEnabled (have); clear.setEnabled (mask != 0);
    play.setButtonText (proc.auditioning ? "Stop" : "Play");
    play.setToggleState (proc.auditioning, dontSendNotification);
    historyText = have ? String (proc.historyIndex() + 1) + " of " + String (proc.historySize()) : String ("No melody");
    variationSource = have ? String (e.root->name) : String ("Nothing yet");
    if (statusTicks <= 0) status = have ? String (e.pattern->name) + ", " + String (roundToInt (e.pattern->lengthBeats / e.pattern->beatsPerBar)) + " bars, " + String ((int) e.pattern->notes.size()) + " notes" : String();
    canvas.repaint();
}

void DittyEditor::say (const String& s) { status = s; statusTicks = 240; refresh(); }

void DittyEditor::timerCallback()
{
    if (statusTicks > 0 && --statusTicks == 0) refresh();
    if (proc.stateVersion() != seenVersion || (*proc.params.getRawParameterValue ("sync") > 0.5f) != seenSync) refresh();
    if (seenSync && std::abs (proc.currentBpm() - seenBpm) > 0.04)
    {
        seenBpm = proc.currentBpm();
        canvas.repaint (syncManual.getRight(), at::setup, 90, 60);
    }
    roll.setPlayhead (proc.playheadBeat());
}

void DittyEditor::dragOut (Component& source)
{
    if (dragging || proc.current().pattern == nullptr) return;
    auto file = proc.writeDragFile();
    if (file == File()) { say ("Couldn't write the MIDI file. Try Save MIDI instead."); return; }
    dragging = true;
    Component::SafePointer<DittyEditor> safe (this);
    if (! performExternalDragDropOfFiles ({ file.getFullPathName() }, false, &source, [safe] { if (safe != nullptr) safe->dragging = false; }))
        dragging = false;
}

bool DittyEditor::isInterestedInFileDrag (const StringArray& files)
{
    return ! dragging && files.size() == 1 && File (files[0]).hasFileExtension ("mid;midi");
}
void DittyEditor::filesDropped (const StringArray& files, int, int) { fileOver = false; repaint(); doImport (File (files[0])); }
void DittyEditor::doImport (const File& f) { say (proc.importMidi (f)); }
