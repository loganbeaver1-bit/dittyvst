#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <deque>
#include "Engine.h"

class DittyProcessor final : public juce::AudioProcessor
{
public:
    using PatternPtr = std::shared_ptr<const ditty::Pattern>;
    struct Entry { PatternPtr pattern, root; }; // root = the melody a variation came from (itself if not a variation)

    DittyProcessor();

    // --- Actions, called by the editor on the message thread ---
    void generate();
    void makeVariation();
    juce::String importMidi (const juce::File&);              // returns a message for the user
    bool writeMidi (const juce::File&) const;
    juce::File writeDragFile() const;                         // permanent copy, so the DAW can keep referring to it
    juce::String suggestedFileName() const;
    void stepHistory (int delta);
    void toggleTrait (int);
    void surpriseTraits();
    void setArp (std::array<int, ditty::maxArpSteps>, int length);

    // --- What the editor shows ---
    Entry current() const;
    int historyIndex() const, historySize() const;
    ditty::Mask traitMask() const;
    std::array<int, ditty::maxArpSteps> arpSteps() const;
    int arpLength() const;
    double currentBpm() const          { return shownBpm.load(); }
    double playheadBeat() const        { return shownBeat.load(); } // -1 when stopped
    int stateVersion() const           { return version.load(); }
    std::atomic<bool> auditioning { false };

    static double rateBeats (int division) { return ditty::divisions()[(size_t) division].beats; }
    juce::AudioProcessorValueTreeState params;

    // --- AudioProcessor ---
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Ditty"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

private:
    ditty::Settings settings() const;
    int choice (const char* id) const { return (int) std::lround (params.getRawParameterValue (id)->load()); }
    void setParam (const char* id, float plainValue);
    void push (Entry);
    void publish();

    // Everything the user made. Guarded by modelLock, never touched by the audio thread.
    juce::CriticalSection modelLock;
    std::deque<Entry> history;
    int position = -1, melodyCount = 0, variationCount = 0;
    ditty::Mask mask = 0;
    std::array<int, ditty::maxArpSteps> arp { 1, 3, 2, 4, 3, 5, 4, 2 };
    int arpLen = 8;
    juce::Random random;

    // Handover to the audio thread, which only ever try-locks.
    juce::SpinLock playLock;
    PatternPtr playing;
    int playingId = 0;
    std::atomic<int> version { 1 };

    // Audio thread only
    struct Sounding { int pitch = -1; double samplesLeft = 0; };
    std::array<Sounding, 64> sounding;
    struct Voice { bool on = false; int pitch = 0; double phase = 0, inc = 0; float level = 0, env = 0, target = 0; };
    std::array<Voice, 16> voices;
    int lastPlayingId = 0;
    double rate = 44100, freeBeat = 0, expectedBeat = -1;
    bool wasRunning = false;
    juce::MidiBuffer generated;
    void allNotesOff (int sample);
    void startNote (const ditty::Note&, int sample, double samplesPerBeat);
    void renderPreview (juce::AudioBuffer<float>&, float gain);
    std::atomic<double> shownBpm { 120 }, shownBeat { -1 }, hostBeatsPerBar { 4 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DittyProcessor)
};
