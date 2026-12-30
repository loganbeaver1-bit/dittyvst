#pragma once
// Ditty melody engine. Plain C++17 with no JUCE dependency, so it can be tested on its own.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace ditty
{
// All times are in quarter-note beats.
struct Note { double start = 0, length = 1; int pitch = 60, velocity = 96; };

struct Pattern
{
    std::vector<Note> notes;
    double lengthBeats = 32.0, beatsPerBar = 4.0;
    double phraseBeats = 0; // call and response: length of each phrase, 0 when not used
    std::string name;

    int  phraseCount() const { return phraseBeats > 0 ? int ((lengthBeats - 1.0e-6) / phraseBeats) + 1 : 0; }
    // Phrases alternate; a leftover last phrase answers too, so the melody always ends resolved.
    bool isResponse (int phrase) const { return phrase % 2 == 1 || (phrase > 0 && phrase == phraseCount() - 1); }
};

struct Scale    { const char* name; std::vector<int> steps; };
struct Division { const char* name; double beats; };
enum class Group { mood, style, motion, arp, core };

// How a trait bends the generator. Values of all selected traits are added together.
struct Feel
{
    double reg = 0;        // register shift, semitones
    double density = 0;    // chance that a grid step starts a note
    double gate = 0;       // note length relative to the gap available
    double leap = 0;       // chance of jumping instead of stepping
    double tension = 0;    // + pulls to dark/dissonant scale notes, - to bright ones
    double sync = 0;       // syncopation
    double vel = 0, velVar = 0;
    double repeat = 0;     // how much phrases repeat
    double swing = 0;
    double slope = 0;      // rising / falling
    double stable = 0;     // chord tones on strong beats
    double octaves = 0;    // octave doubling
    double harmony = 0;    // added chord tone above
    double ratchet = 0;    // rapid repeated hits
    double pedal = 0;      // weak-beat notes drop to a muted low root (metalcore riffing)
    double chug = 0;       // the same on strong beats
    double run = 0;        // chance that a phrase is a fast scale sequence
    int    speed = 0;      // -1 = half speed, +1 = double speed
};

struct Trait { const char* name; Group group; Feel feel; int opposite; };

enum TraitId { Dark, Light, Evil, Fun, Sad, Dreamy, Tense, Epic, Chill,
               Poppy, Heavy, Clean, Funky, Trap, Jazzy, Retro, Hypnotic,
               Quick, Slow, LongNotes, ShortNotes, Sparse, Busy, Smooth, Jumpy, Rising, Falling,
               ArpUp, ArpUpDown, ArpCustom,
               // Saved projects store these positions, so only ever add new traits at the end
               AnthemLead, Breakdown, PedalRiff, Industrial, Ethereal, Moody, ShredRun, SicklySweet, numTraits };

using Mask = uint64_t; // one bit per trait

const std::vector<Scale>&    scales();
const std::vector<Division>& divisions();
const std::vector<Trait>&    traits();
const char* keyName (int key);

constexpr int defaultDivision = 8, maxArpSteps = 8, maxArpValue = 8;

// Turns a trait on or off, clearing its opposite (Quick/Slow, one arpeggio at a time...).
Mask toggleTrait (Mask mask, int trait);

struct Settings
{
    int key = 0, scale = 1, bars = 8, division = defaultDivision, octave = 0;
    double beatsPerBar = 4.0;
    Mask traits = 0;
    std::array<int, maxArpSteps> arpSteps { 1, 3, 2, 4, 3, 5, 4, 2 }; // 0 = rest, 1.. = chord tone
    int arpLength = 8;
    bool callResponse = false;
};

Pattern generate (const Settings&, uint64_t seed);

// amount 0..1. Notes that are not changed keep their exact original timing and pitch.
Pattern vary (const Pattern& source, const Settings&, double amount, uint64_t seed);

bool   inScale (int pitch, int key, int scale);
double scaleFit (const Pattern&, int key, int scale);            // 0..1, weighted by note length
void   detectKey (const Pattern&, int& key, int& scale);         // major or natural minor
}
