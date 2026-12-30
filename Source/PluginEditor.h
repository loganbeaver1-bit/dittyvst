#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

namespace theme
{
const juce::Colour text { 0xfff1ecec }, muted { 0xffb0a5a7 }, key { 0xff26272c }, keyTop { 0xff3a3b42 }, groove { 0xff060607 },
                   screen { 0xff070708 }, screenLine { 0xff17141a }, screenBeat { 0xff3a1a22 }, screenText { 0xffc08f98 },
                   neon { 0xffff2742 }, hot { 0xffffb3bb }, deep { 0xff8c0d20 }, lit { 0xff4a0c17 }, white { 0xffffffff };
}

// Soft light around a shape, brightest at its edge.
void neonGlow (juce::Graphics&, juce::Rectangle<float>, float corner, float spread, float strength = 1.0f);

class DittyLook final : public juce::LookAndFeel_V4
{
public:
    DittyLook();
    juce::Font text (float size, bool bold = false) const;
    juce::Font logo (float size) const;
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return text (15.0f); }
    juce::Font getPopupMenuFont() override { return text (15.0f); }
    juce::Font getLabelFont (juce::Label&) override { return text (15.0f); }
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    int getSliderThumbRadius (juce::Slider&) override { return 9; }
private:
    juce::Typeface::Ptr medium, bold, black;
};

class DittyEditor;

// Piano roll. Also a drag source: grab it anywhere and drop it in the DAW.
class RollView final : public juce::Component
{
public:
    explicit RollView (DittyEditor& e) : editor (e) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); setTitle ("Piano roll"); }
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void setPlayhead (double);
private:
    juce::Rectangle<float> grid() const;
    DittyEditor& editor;
    double playhead = -1;
};

class DragTile final : public juce::Component
{
public:
    explicit DragTile (DittyEditor& e) : editor (e) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); setTitle ("Drag MIDI to your DAW"); }
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
private:
    DittyEditor& editor;
};

// Draw bars to set each step of Arp 3.
class ArpSteps final : public juce::Component
{
public:
    explicit ArpSteps (DittyProcessor& p) : proc (p) { setTitle ("Arp 3 steps"); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { edit (e); }
    void mouseDrag (const juce::MouseEvent& e) override { edit (e); }
private:
    void edit (const juce::MouseEvent&);
    DittyProcessor& proc;
};

// Everything is laid out once at 980 x 763 inside a metal frame, and scaled as a whole.
class DittyEditor final : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget,
                          public juce::DragAndDropContainer, private juce::Timer
{
public:
    static constexpr int baseWidth = 980, baseHeight = 763, trim = 36,
                         fullWidth = baseWidth + trim * 2, fullHeight = baseHeight + trim * 2;

    explicit DittyEditor (DittyProcessor&);
    ~DittyEditor() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { fileOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { fileOver = false; repaint(); }
    void filesDropped (const juce::StringArray&, int, int) override;

    void dragOut (juce::Component&);
    DittyProcessor& proc;
    DittyLook look;

private:
    struct Canvas final : juce::Component
    {
        explicit Canvas (DittyEditor& e) : editor (e) {}
        void paint (juce::Graphics& g) override { editor.paintCanvas (g); }
        DittyEditor& editor;
    };
    using APVTS = juce::AudioProcessorValueTreeState;

    void paintCanvas (juce::Graphics&);
    void renderMetal (float pixelScale);
    void layoutCanvas();
    void timerCallback() override;
    void refresh();
    void say (const juce::String&);
    void doImport (const juce::File&);

    Canvas canvas { *this };
    juce::TextButton syncDaw { "DAW" }, syncManual { "Manual" }, generate { "Generate" }, surprise { "Surprise me" }, clear { "Clear" },
                     previous { "<" }, next { ">" }, play { "Play" }, save { "Save MIDI" }, load { "Load MIDI" }, vary { "Make variation" },
                     follow { "Play with DAW" }, callResponse { "Call and response" }, fewer { "-" }, more { "+" };
    juce::Slider bpm, rate, bars, amount, preview;
    juce::ComboBox key, scale, octave;
    juce::OwnedArray<juce::TextButton> chips;
    RollView roll { *this };
    DragTile tile { *this };
    ArpSteps arp { proc };
    juce::TooltipWindow tooltips { this };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::OwnedArray<APVTS::SliderAttachment> sliderLinks;
    juce::OwnedArray<APVTS::ComboBoxAttachment> comboLinks;
    std::unique_ptr<APVTS::ButtonAttachment> followLink, callLink;
    juce::String status, variationSource, historyText;
    juce::Image metal; // the frame and faceplate, redrawn only when the window size changes
    int seenVersion = 0, statusTicks = 0;
    bool seenSync = true, dragging = false, fileOver = false;
    double seenBpm = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DittyEditor)
};
