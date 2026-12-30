#include "PluginEditor.h"
#include <BinaryData.h>

using namespace juce;

// ================================================================ look

DittyLook::DittyLook()
{
    medium = Typeface::createSystemTypefaceFor (BinaryData::FiraSansMedium_ttf, BinaryData::FiraSansMedium_ttfSize);
    bold   = Typeface::createSystemTypefaceFor (BinaryData::FiraSansBold_ttf, BinaryData::FiraSansBold_ttfSize);
    black  = Typeface::createSystemTypefaceFor (BinaryData::ArchivoBlackRegular_ttf, BinaryData::ArchivoBlackRegular_ttfSize);
    setColour (ComboBox::textColourId, theme::ink);
    setColour (PopupMenu::backgroundColourId, theme::white);
    setColour (PopupMenu::textColourId, theme::ink);
    setColour (PopupMenu::highlightedBackgroundColourId, theme::ink);
    setColour (PopupMenu::highlightedTextColourId, theme::note);
    setColour (Slider::textBoxTextColourId, theme::ink);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxHighlightColourId, theme::note);
    setColour (Label::textColourId, theme::ink);
    setColour (TextEditor::textColourId, theme::ink);
    setColour (TextEditor::backgroundColourId, theme::white);
    setColour (TextEditor::highlightColourId, theme::note);
    setColour (TextEditor::highlightedTextColourId, theme::ink);
    setColour (TextEditor::focusedOutlineColourId, theme::ink);
    setColour (CaretComponent::caretColourId, theme::ink);
}

Font DittyLook::text (float size, bool b) const { return Font (FontOptions (b ? bold : medium).withHeight (size)); }
Font DittyLook::logo (float size) const         { return Font (FontOptions (black).withHeight (size)); }
Typeface::Ptr DittyLook::getTypefaceForFont (const Font& f)
{
    return f.getTypefaceName() == Font::getDefaultSansSerifFontName() ? (f.isBold() ? bold : medium) : LookAndFeel_V4::getTypefaceForFont (f);
}

void DittyLook::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    const auto style = b.getProperties()["style"].toString();
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    Colour fill = b.getToggleState() ? theme::ink : style == "action" ? theme::action : style == "strong" ? theme::ink : theme::white.withAlpha (0.62f);
    if (over && b.isEnabled()) fill = b.getToggleState() || style.isNotEmpty() ? fill.brighter (0.18f) : theme::white;
    if (down) fill = fill.darker (0.15f);
    if (! b.isEnabled()) fill = fill.withMultipliedAlpha (0.45f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, 5.0f);
    if (b.hasKeyboardFocus (true))
    {
        g.setColour (theme::action);
        g.drawRoundedRectangle (r.reduced (1.0f), 4.0f, 2.0f);
    }
}

void DittyLook::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    const auto style = b.getProperties()["style"].toString();
    g.setColour ((b.getToggleState() ? theme::note : style.isNotEmpty() ? theme::white : theme::ink).withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.5f));
    g.setFont (text (style == "action" ? 21.0f : 15.0f, style.isNotEmpty()));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 0), Justification::centred, 1, 0.8f);
}

void DittyLook::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& c)
{
    g.setColour (theme::white.withAlpha (c.isMouseOver (true) ? 1.0f : 0.62f));
    g.fillRoundedRectangle (0.5f, 0.5f, (float) w - 1, (float) h - 1, 5.0f);
    if (c.hasKeyboardFocus (true)) { g.setColour (theme::action); g.drawRoundedRectangle (1.5f, 1.5f, (float) w - 3, (float) h - 3, 4.0f, 2.0f); }
    Path p;
    const float x = (float) w - 16, y = (float) h * 0.5f;
    p.startNewSubPath (x - 4, y - 2); p.lineTo (x, y + 3); p.lineTo (x + 4, y - 2);
    g.setColour (theme::ink);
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
        g.setColour (theme::white.withAlpha (s.isMouseOver (true) ? 1.0f : 0.62f));
        g.fillRoundedRectangle (s.getLocalBounds().toFloat().reduced (0.5f), 5.0f);
        return;
    }
    const float cy = (float) y + (float) h * 0.5f, left = (float) x, right = (float) (x + w);
    const float alpha = s.isEnabled() ? 1.0f : 0.4f;
    g.setColour (theme::ink.withAlpha (0.28f * alpha));
    g.fillRoundedRectangle (left, cy - 2, right - left, 4, 2);
    if (const int stops = s.getProperties()["stops"]; stops > 1)
        for (int i = 0; i < stops; ++i)
            g.fillRect (left + (right - left) * (float) i / (float) (stops - 1) - 0.75f, cy + 8, 1.5f, 5.0f);
    g.setColour (theme::ink.withAlpha (alpha));
    g.fillRoundedRectangle (left, cy - 2, pos - left, 4, 2);
    g.fillEllipse (pos - 8, cy - 8, 16, 16);
    g.setColour (s.hasKeyboardFocus (true) ? theme::action : theme::note.withAlpha (alpha));
    g.fillEllipse (pos - 3.5f, cy - 3.5f, 7, 7);
}

// ================================================================ piano roll

Rectangle<float> RollView::grid() const { return getLocalBounds().toFloat().withTrimmedLeft (38).withTrimmedTop (22).withTrimmedBottom (8).withTrimmedRight (8); }

void RollView::paint (Graphics& g)
{
    g.setColour (theme::screen);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 7.0f);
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
        if (answer) { g.setColour (theme::screenText.withAlpha (0.10f)); g.fillRect (x, area.getY(), w, area.getHeight()); }
        g.setColour (theme::screenText);
        if (w > 90) g.drawText (answer ? "Response" : "Call", Rectangle<float> (x + 24, area.getY() - 18, w - 26, 15), Justification::centredLeft);
    }
    for (auto& n : p->notes)
    {
        const float x = xFor (n.start), w = jmax (2.0f, xFor (n.start + n.length) - x - 1.0f);
        const bool active = playhead >= n.start && playhead < n.start + n.length;
        g.setColour (active ? theme::white : theme::note.interpolatedWith (theme::screen, 0.45f * (1.0f - (float) n.velocity / 127.0f)));
        g.fillRoundedRectangle (x, yFor (n.pitch) + 0.5f, w, jmax (2.0f, row - 1.0f), jmin (2.5f, row * 0.3f));
    }
    if (playhead >= 0) { g.setColour (theme::action.brighter (0.3f)); g.fillRect (xFor (playhead) - 1, area.getY() - 4, 2.0f, area.getHeight() + 4); }
}

void RollView::setPlayhead (double b) { if (std::abs (b - playhead) > 1.0e-4) { playhead = b; repaint(); } }
void RollView::mouseDrag (const MouseEvent& e) { if (e.getDistanceFromDragStart() > 6) editor.dragOut (*this); }
void DragTile::mouseDrag (const MouseEvent& e) { if (e.getDistanceFromDragStart() > 4) editor.dragOut (*this); }

void DragTile::paint (Graphics& g)
{
    const bool ready = editor.proc.current().pattern != nullptr;
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (theme::note.withAlpha (ready ? 1.0f : 0.4f).brighter (isMouseOver() && ready ? 0.25f : 0.0f));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (theme::ink.withAlpha (ready ? 1.0f : 0.5f));
    for (int c = 0; c < 2; ++c) for (int d = 0; d < 3; ++d) g.fillEllipse (14.0f + (float) c * 7, r.getCentreY() - 8.5f + (float) d * 7, 3, 3);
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
        g.setColour (theme::screen.withAlpha (used ? 1.0f : 0.2f));
        g.fillRoundedRectangle (r, 3.0f);
        if (! used) continue;
        const int v = s[(size_t) i];
        if (v == 0) { g.setColour (theme::screenText); g.fillRect (r.getCentreX() - 4, h * 0.5f - 1, 8.0f, 2.0f); }
        else        { g.setColour (theme::note); g.fillRoundedRectangle (r.getX() + 2, h - (float) v * unit + 1, r.getWidth() - 4, unit - 1, 1.5f);
                      g.setColour (theme::note.withAlpha (0.25f)); g.fillRect (r.getX() + 2, h - (float) (v - 1) * unit, r.getWidth() - 4, (float) (v - 1) * unit); }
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
    getConstrainer()->setFixedAspectRatio ((double) baseWidth / baseHeight);
    setResizeLimits (baseWidth * 7 / 10, baseHeight * 7 / 10, baseWidth * 2, baseHeight * 2);
    setSize (baseWidth, baseHeight);
    startTimerHz (30);
}

DittyEditor::~DittyEditor() { setLookAndFeel (nullptr); }

void DittyEditor::paint (Graphics& g) { g.fillAll (theme::chassis); }
void DittyEditor::resized()
{
    canvas.setBounds (0, 0, baseWidth, baseHeight);
    canvas.setTransform (AffineTransform::scale ((float) getWidth() / (float) baseWidth, (float) getHeight() / (float) baseHeight));
}

void DittyEditor::paintOverChildren (Graphics& g)
{
    if (! fileOver) return;
    g.fillAll (theme::screen.withAlpha (0.86f));
    g.setColour (theme::note);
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
    g.setColour (theme::ink);
    g.setFont (look.logo (30.0f));
    g.drawText ("Ditty", 16, 10, 120, 36, Justification::centredLeft);
    g.setFont (look.text (15.0f));
    g.drawFittedText (status, 140, 10, at::right - 140, 36, Justification::centredRight, 2, 0.85f);

    auto label = [&] (const String& s, int x, int y, int w, Justification j = Justification::centredLeft)
    { g.setColour (theme::muted); g.setFont (look.text (14.0f)); g.drawText (s, x, y, w, 18, j); };
    auto value = [&] (const String& s, int x, int y, int w)
    { g.setColour (theme::ink); g.setFont (look.text (15.0f, true)); g.drawText (s, x, y, w, 18, Justification::centredRight); };

    const int y = at::setup + 2;
    label ("Tempo", 16, y, 80);
    if (seenSync)
    {
        g.setColour (theme::ink); g.setFont (look.text (17.0f, true));
        g.drawText (String (proc.currentBpm(), 1), 152, y + 22, 68, 32, Justification::centred);
    }
    label ("Note rate", 246, y, 80);
    value (ditty::divisions()[(size_t) jlimit (0, (int) ditty::divisions().size() - 1, roundToInt (rate.getValue()))].name, 320, y, 140);
    label ("Bars", 492, y, 60);           value (String (roundToInt (bars.getValue())), 560, y, 60);
    label ("Key", 648, y, 60);            label ("Scale", 720, y, 100);     label ("Octave", 894, y, 70);

    const char* groups[] { "Mood", "Style", "Metalcore", "Motion", "Arpeggio" };
    for (int i = 0; i < 5; ++i) label (groups[i], 16, at::traits + i * 43 + (i == 4 ? 13 : 9), 68);

    g.setColour (theme::ink);
    g.setFont (look.text (15.0f, true));
    g.drawFittedText (historyText, 352, at::make, 84, 54, Justification::centred, 2);

    g.setColour (theme::ink.withAlpha (0.18f));
    g.fillRect (16, at::variation - 6, at::right - 16, 1);
    const int v = at::variation + 8;
    label ("Variation of", 130, v, 180);
    g.setColour (theme::ink); g.setFont (look.text (15.0f, true));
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
