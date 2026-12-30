#include "Engine.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace ditty
{
namespace
{
constexpr double eps = 1.0e-6;

// Own generator: the standard distributions give different results per compiler.
struct Rng
{
    uint64_t s;
    explicit Rng (uint64_t seed) : s (seed) {}
    uint64_t next()
    {
        uint64_t z = (s += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
    double unit()              { return double (next() >> 11) * (1.0 / 9007199254740992.0); }
    bool   chance (double p)   { return unit() < p; }
    int    range (int a, int b){ return a + int (next() % uint64_t (b - a + 1)); }
    template <class T> const T& pick (const std::vector<T>& v) { return v[size_t (range (0, int (v.size()) - 1))]; }
};

double clampd (double v, double lo, double hi) { return std::max (lo, std::min (hi, v)); }
int floorDiv (int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
bool has (Mask mask, int t) { return ((mask >> t) & Mask (1)) != 0; }

Feel combine (Mask mask)
{
    Feel f;
    f.density = 0.66; f.gate = 0.88; f.leap = 0.24; f.sync = 0.2; f.vel = 88; f.velVar = 7;
    f.repeat = 0.5; f.stable = 0.72;
    for (int i = 0; i < numTraits; ++i)
    {
        if (! has (mask, i)) continue;
        const auto& d = traits()[size_t (i)].feel;
        f.reg += d.reg; f.density += d.density; f.gate += d.gate; f.leap += d.leap; f.tension += d.tension;
        f.sync += d.sync; f.vel += d.vel; f.velVar += d.velVar; f.repeat += d.repeat; f.swing += d.swing;
        f.slope += d.slope; f.stable += d.stable; f.octaves += d.octaves; f.harmony += d.harmony;
        f.ratchet += d.ratchet; f.pedal += d.pedal; f.chug += d.chug; f.run += d.run; f.speed += d.speed;
    }
    f.reg = clampd (f.reg, -24, 16);        f.density = clampd (f.density, 0.2, 0.97);
    f.gate = clampd (f.gate, 0.25, 1.0);    f.leap = clampd (f.leap, 0.02, 0.8);
    f.tension = clampd (f.tension, -1, 1);  f.sync = clampd (f.sync, 0, 0.9);
    f.vel = clampd (f.vel, 45, 112);        f.velVar = clampd (f.velVar, 0, 22);
    f.repeat = clampd (f.repeat, 0.05, 1);  f.swing = clampd (f.swing, 0, 1);
    f.stable = clampd (f.stable, 0.15, 1);  f.octaves = clampd (f.octaves, 0, 0.9);
    f.harmony = clampd (f.harmony, 0, 0.6); f.ratchet = clampd (f.ratchet, 0, 0.5);
    f.pedal = clampd (f.pedal, 0, 0.95);    f.chug = clampd (f.chug, 0, 0.9);  f.run = clampd (f.run, 0, 1);
    return f;
}

// Converts between scale degrees (0 = root near middle C) and MIDI pitches.
struct Tuning
{
    const std::vector<int>& st;
    int root, n;
    Tuning (int key, int scale) : st (scales()[size_t (scale)].steps), root (60 + (key > 6 ? key - 12 : key)), n (int (st.size())) {}

    int interval (int deg) const { int o = floorDiv (deg, n); return st[size_t (deg - o * n)]; }
    int pitch (int deg) const    { return root + 12 * floorDiv (deg, n) + interval (deg); }
    int nearest (int p) const
    {
        int best = 0, bd = 999, base = floorDiv (p - root, 12) * n;
        for (int d = base - 1; d <= base + n + 1; ++d)
            if (std::abs (pitch (d) - p) < bd) { bd = std::abs (pitch (d) - p); best = d; }
        return best;
    }
    // Chord built on a degree, as degree offsets: works for 5, 6, 7 and 12 note scales.
    std::vector<int> chord (int deg, bool seventh) const
    {
        std::vector<int> r { 0 };
        auto add = [&] (std::initializer_list<int> wanted)
        {
            for (int w : wanted)
                for (int d = 1; d < n; ++d)
                    if (pitch (deg + d) - pitch (deg) == w && d > r.back()) { r.push_back (d); return; }
        };
        add ({ 4, 3, 5, 2 });
        // in a real 7-note scale the third is always two degrees up
        if (n == 7) r = { 0, 2 };
        add ({ 7, 6, 8 });
        if (seventh) add ({ 10, 11, 9 });
        return r;
    }
};

struct Cell { double start, length; };

// Splits a span into steps. A leftover shorter than half a step is joined to the last one.
std::vector<Cell> grid (double span, double step)
{
    std::vector<Cell> g;
    for (int i = 0;; ++i)
    {
        double t = i * step;
        if (t >= span - eps) break;
        double len = std::min (step, span - t);
        if (len < step * 0.5 - eps && ! g.empty()) g.back().length += len;
        else g.push_back ({ t, len });
    }
    return g;
}

bool multipleOf (double v, double m) { return std::abs (v / m - std::round (v / m)) < 1.0e-4; }

double weight (double t, double bar)
{
    double p = std::fmod (t + eps, bar) - eps;
    if (p < 1.0e-4) return 1.0;
    if (std::abs (p - bar * 0.5) < 1.0e-4 && multipleOf (p, 1.0)) return 0.8;
    if (multipleOf (p, 1.0)) return 0.6;
    if (multipleOf (p, 0.5)) return 0.35;
    if (multipleOf (p, 0.25)) return 0.15;
    return 0.3;
}

// How dark or bright each interval above the key's root sounds.
const double darkness[12]   { 0.1, 1.0, 0.2, 0.6, 0.0, 0.1, 1.0, 0.0, 0.8, 0.1, 0.5, 0.6 };
const double brightness[12] { 0.3, 0.0, 0.6, 0.0, 1.0, 0.3, 0.1, 0.6, 0.0, 0.9, 0.0, 0.4 };

int colour (const Tuning& tn, int deg, double tension, Rng& r)
{
    if (! r.chance (std::abs (tension) * 0.6)) return deg;
    const double* table = tension > 0 ? darkness : brightness;
    int best = deg; double bs = -1;
    for (int d = deg - 2; d <= deg + 2; ++d)
    {
        double s = table[tn.interval (d)] + r.unit() * 0.35 - 0.12 * std::abs (d - deg);
        if (s > bs) { bs = s; best = d; }
    }
    return best;
}

int snapToChord (const Tuning& tn, int deg, int chordRoot, bool seventh)
{
    auto c = tn.chord (chordRoot, seventh);
    int best = deg, bd = 999;
    for (int o = -4; o <= 4; ++o)
        for (int t : c)
        {
            int d = chordRoot + t + o * tn.n;
            if (std::abs (d - deg) < bd) { bd = std::abs (d - deg); best = d; }
        }
    return best;
}

std::vector<int> chooseProgression (const Feel& f, Mask mask, Rng& r)
{
    using P = std::vector<std::vector<int>>;
    static const P bright  { {0,4,5,3}, {0,3,4,3}, {3,0,4,5}, {0,5,3,4}, {0,3,0,4} },
                   neutral { {0,5,3,4}, {0,4,5,3}, {5,3,0,4}, {0,2,3,4}, {0,3,5,4} },
                   dark    { {0,5,2,6}, {0,0,5,6}, {0,3,5,4}, {0,5,3,4}, {0,2,5,6} },
                   evil    { {0,1,0,6}, {0,0,1,0}, {0,5,1,4}, {0,1,5,4} },
                   still   { {0,0,0,0}, {0,0,5,5}, {0,0,3,3}, {0,0,0,6} },
                   metal   { {0,5,2,6}, {5,6,0,0}, {0,5,6,4}, {0,3,5,6}, {0,0,5,6}, {5,2,6,0} },
                   chug    { {0,0,0,1}, {0,0,0,0}, {0,0,5,1}, {0,0,0,6} },
                   jazz    { {1,4,0,5}, {0,5,1,4}, {2,5,1,4}, {0,3,1,4} };
    if (has (mask, Hypnotic)) return r.pick (still);
    if (has (mask, Breakdown)) return r.pick (chug);
    if (has (mask, AnthemLead) || has (mask, PedalRiff) || has (mask, Industrial) || has (mask, Ethereal)
        || has (mask, Moody) || has (mask, ShredRun)) return r.pick (metal);
    if (has (mask, Jazzy))    return r.pick (jazz);
    if (f.tension > 0.65)     return r.pick (evil);
    if (f.tension > 0.2)      return r.pick (dark);
    if (f.tension < -0.2)     return r.pick (bright);
    return r.pick (neutral);
}

void tidy (Pattern& p, bool mono)
{
    auto& v = p.notes;
    for (auto& n : v)
    {
        n.start = std::max (0.0, n.start);
        n.length = std::min (n.length, p.lengthBeats - n.start);
        while (n.pitch > 108) n.pitch -= 12;
        while (n.pitch < 24)  n.pitch += 12;
        n.velocity = std::max (1, std::min (127, n.velocity));
    }
    v.erase (std::remove_if (v.begin(), v.end(), [] (const Note& n) { return n.length < 0.01; }), v.end());
    std::stable_sort (v.begin(), v.end(), [] (const Note& a, const Note& b)
                      { return a.start < b.start - eps || (std::abs (a.start - b.start) <= eps && a.pitch < b.pitch); });
    std::vector<Note> out;
    for (auto& n : v)
    {
        bool duplicate = false;
        for (auto it = out.rbegin(); it != out.rend(); ++it)
        {
            if (it->pitch != n.pitch && ! mono) continue;
            if (std::abs (it->start - n.start) <= 1.0e-3) { duplicate = true; break; }
            if (it->start + it->length > n.start) it->length = n.start - it->start;
            break;
        }
        if (! duplicate) out.push_back (n);
    }
    v = std::move (out);
}

void applySwing (Pattern& p, double step, double swing)
{
    if (swing < 0.01 || ! (multipleOf (step, 0.25) && step < 0.6) || ! multipleOf (p.beatsPerBar, step * 2)) return;
    const double mid = step * (1.0 + swing * 0.33), pair = step * 2;
    auto warp = [&] (double t)
    {
        double base = std::floor (t / pair + eps) * pair, x = t - base;
        return base + (x <= step ? x * mid / step : mid + (x - step) * (pair - mid) / step);
    };
    for (auto& n : p.notes)
    {
        double e = warp (n.start + n.length);
        n.start = warp (n.start);
        n.length = e - n.start;
    }
}

// Reshapes a finished melody into questions and answers.
void callAndResponse (Pattern& p, const Tuning& tn, const Feel& f, bool arp, int pedalPitch, double step, Rng& r)
{
    const double bar = p.beatsPerBar;
    const int bars = int (std::lround (p.lengthBeats / bar));
    double phrase = bars >= 8 ? bar * 2 : bars >= 2 ? bar : bar * 0.5;
    while (phrase < step * 3 && phrase * 4 <= p.lengthBeats + eps) phrase *= 2; // room for slow note rates
    p.phraseBeats = phrase;

    const bool hasPedal = f.pedal > 0 || f.chug > 0;
    auto isPedal = [&] (const Note& n) { return hasPedal && n.pitch == pedalPitch; };
    auto shiftNote = [&] (Note& n, int by) { if (! isPedal (n)) n.pitch = tn.pitch (tn.nearest (n.pitch) + by); };
    const int answer = arp ? (f.reg > 4 ? -tn.n : tn.n) : r.pick (std::vector<int> { -4, -2, -2, 2, 2, 4 });

    std::vector<Note> out, call;
    for (int i = 0; i < p.phraseCount(); ++i)
    {
        const bool response = p.isResponse (i);
        const double from = i * phrase, end = std::min (p.lengthBeats, from + phrase);
        std::vector<Note> mine;
        for (auto n : p.notes) if (n.start >= from - eps && n.start < end - eps) { n.start -= from; mine.push_back (n); }

        if (response)
        {
            // Open with the call's rhythm and shape, moved to its own register, then go its own way.
            if (! arp && ! call.empty())
            {
                mine.erase (std::remove_if (mine.begin(), mine.end(), [&] (const Note& n) { return n.start < phrase * 0.5 - eps; }), mine.end());
                std::vector<Note> echo;
                for (auto& n : call) if (n.start < phrase * 0.5 - eps && n.start < end - from - eps) echo.push_back (n);
                mine.insert (mine.begin(), echo.begin(), echo.end());
            }
            if (mine.empty()) mine = call;
            for (auto& n : mine) { shiftNote (n, answer); n.velocity -= 8; }
        }

        // Breathe: a long gap after the call, a short one after the response.
        const double stop = std::min (end - from, phrase * (response ? 0.875 : 0.75));

        // Sparse melodies can leave a phrase with nothing to say, so give it at least one note.
        if (mine.empty() && ! p.notes.empty()) { mine.push_back (p.notes.front()); mine.front().start = stop; }
        if (! mine.empty() && mine.front().start >= stop - eps)
        {
            const double was = mine.front().start;
            for (auto& n : mine) if (std::abs (n.start - was) < eps) n.start = 0;
        }
        std::vector<Note> kept;
        for (auto n : mine)
            if (n.start < stop - eps) { n.length = std::min (n.length, std::max (0.05, stop - n.start)); kept.push_back (n); }

        if (! arp && ! kept.empty())
        {
            // The call hangs on an open note; the response comes home to the root.
            double lastStart = 0;
            for (auto& n : kept) lastStart = std::max (lastStart, n.start);
            int delta = 0; bool found = false;
            for (auto& n : kept)
            {
                if (n.start < lastStart - eps) continue;
                if (! found)
                {
                    found = true;
                    const int deg = tn.nearest (n.pitch);
                    int target = tn.n * int (std::lround (double (deg) / tn.n));
                    if (! response)
                    {
                        target = snapToChord (tn, deg, int (std::lround (4 * tn.n / 7.0)) % tn.n, false);
                        if (tn.interval (target) == 0) ++target;
                    }
                    delta = target - deg;
                }
                n.pitch = tn.pitch (tn.nearest (n.pitch) + delta);
                if (f.gate >= 0.6) n.length = std::max (n.length, stop - n.start);
            }
        }
        if (! response) call = kept;
        for (auto n : kept) { n.start += from; out.push_back (n); }
    }
    p.notes = std::move (out);
}

struct MotifNote { double start, length; int degree; bool pedal, run; };
using Motif = std::vector<MotifNote>;

Motif makeMotif (const std::vector<Cell>& steps, double span, double bar, double step, const Feel& f, bool arp, bool exact, Rng& r)
{
    std::vector<Cell> on;
    for (size_t i = 0; i < steps.size(); ++i)
    {
        double w = weight (steps[i].start, bar);
        double p = f.density + (w - 0.45) * 0.8 * (1.0 - 1.9 * f.sync);
        if (i == 0) p = std::max (p, 0.95 - f.sync * 0.5);
        if (arp)    p = exact && f.density >= 0.6 ? 1.0 : p + 0.28;
        if (r.chance (clampd (p, 0.05, 1.0))) on.push_back (steps[i]);
    }
    while (on.size() < std::min<size_t> (2, steps.size()))
    {
        auto c = r.pick (steps);
        if (std::none_of (on.begin(), on.end(), [&] (const Cell& x) { return std::abs (x.start - c.start) < eps; })) on.push_back (c);
        std::sort (on.begin(), on.end(), [] (const Cell& a, const Cell& b) { return a.start < b.start; });
    }
    Motif m;
    int deg = r.pick (std::vector<int> { 0, 0, 2, 2, 4, 1 }), lastLeap = 0;
    const bool run = ! arp && r.chance (f.run);
    const int runBase = r.range (-2, 2), runDir = r.chance (0.5 + 0.4 * f.slope) ? 1 : -1, runSize = r.range (3, 4);
    for (size_t i = 0; i < on.size(); ++i)
    {
        double gap = (i + 1 < on.size() ? on[i + 1].start : span) - on[i].start;
        double len = f.gate >= 0.6 ? gap * f.gate : std::min (gap, step * f.gate);
        const bool pedal = ! arp && r.chance (weight (on[i].start, bar) >= 0.6 ? f.chug : f.pedal);
        if (run) // the classic sequence 1234, 2345, 3456... turning around at the edge of the range
        {
            const int k = int (i), climb = (k / runSize) % 8;
            deg = runBase + runDir * (k % runSize + (climb < 5 ? climb : 8 - climb));
        }
        m.push_back ({ on[i].start, pedal ? std::min (len, step * 0.6) : len, deg, pedal, run && ! pedal });
        if (run) continue;

        double up = clampd (0.5 + f.slope * 0.22 - deg * 0.09, 0.08, 0.92);
        if (lastLeap != 0) { deg += lastLeap > 0 ? -1 : 1; lastLeap = 0; }
        else if (r.chance (f.leap))
        {
            int size = r.range (2, f.leap > 0.45 ? 6 : 4);
            lastLeap = r.chance (up) ? size : -size;
            deg += lastLeap;
        }
        else if (! r.chance (0.12)) deg += r.chance (up) ? 1 : -1;
        deg = std::max (-5, std::min (8, deg));
    }
    return m;
}
} // namespace

const char* keyName (int key)
{
    static const char* names[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return names[((key % 12) + 12) % 12];
}

const std::vector<Scale>& scales()
{
    static const std::vector<Scale> s {
        { "Major", {0,2,4,5,7,9,11} },            { "Minor", {0,2,3,5,7,8,10} },
        { "Harmonic Minor", {0,2,3,5,7,8,11} },   { "Melodic Minor", {0,2,3,5,7,9,11} },
        { "Dorian", {0,2,3,5,7,9,10} },           { "Phrygian", {0,1,3,5,7,8,10} },
        { "Lydian", {0,2,4,6,7,9,11} },           { "Mixolydian", {0,2,4,5,7,9,10} },
        { "Locrian", {0,1,3,5,6,8,10} },          { "Phrygian Dominant", {0,1,4,5,7,8,10} },
        { "Double Harmonic", {0,1,4,5,7,8,11} },  { "Hungarian Minor", {0,2,3,6,7,8,11} },
        { "Major Pentatonic", {0,2,4,7,9} },      { "Minor Pentatonic", {0,3,5,7,10} },
        { "Blues", {0,3,5,6,7,10} },              { "Whole Tone", {0,2,4,6,8,10} },
        { "Hirajoshi", {0,2,3,7,8} },             { "Chromatic", {0,1,2,3,4,5,6,7,8,9,10,11} } };
    return s;
}

const std::vector<Division>& divisions()
{
    static const std::vector<Division> d {
        { "1/1", 4.0 }, { "1/2 dotted", 3.0 }, { "1/2", 2.0 }, { "1/4 dotted", 1.5 }, { "1/2 triplet", 4.0 / 3 },
        { "1/4", 1.0 }, { "1/8 dotted", 0.75 }, { "1/4 triplet", 2.0 / 3 }, { "1/8", 0.5 }, { "1/16 dotted", 0.375 },
        { "1/8 triplet", 1.0 / 3 }, { "1/16", 0.25 }, { "1/16 triplet", 1.0 / 6 }, { "1/32", 0.125 } };
    return d;
}

const std::vector<Trait>& traits()
{
    static const std::vector<Trait> t = []
    {
        std::vector<Trait> v;
        auto add = [&v] (const char* name, Group g, int opposite, auto set) { Feel f; set (f); v.push_back ({ name, g, f, opposite }); };
        #define T(name, group, opp, ...) add (name, Group::group, opp, [] (Feel& f) { __VA_ARGS__; });
        T ("Dark",     mood, Light,  f.reg = -8; f.tension = 0.45; f.vel = -6; f.gate = 0.05)
        T ("Light",    mood, Dark,   f.reg = 8; f.tension = -0.45; f.vel = -8; f.gate = -0.1)
        T ("Evil",     mood, -1,     f.reg = -6; f.tension = 0.85; f.leap = 0.12; f.stable = -0.35; f.vel = 6)
        T ("Fun",      mood, Sad,    f.tension = -0.35; f.sync = 0.18; f.leap = 0.15; f.gate = -0.32; f.density = 0.08; f.velVar = 4)
        T ("Sad",      mood, Fun,    f.tension = 0.25; f.density = -0.18; f.slope = -0.35; f.leap = -0.1; f.vel = -14; f.gate = 0.1)
        T ("Dreamy",   mood, -1,     f.reg = 5; f.density = -0.12; f.gate = 0.12; f.harmony = 0.35; f.vel = -16; f.stable = -0.15)
        T ("Tense",    mood, Chill,  f.tension = 0.5; f.repeat = 0.2; f.stable = -0.3; f.sync = 0.12; f.density = 0.1; f.leap = -0.1)
        T ("Epic",     mood, -1,     f.octaves = 0.5; f.leap = 0.12; f.vel = 16; f.stable = 0.2; f.slope = 0.25)
        T ("Chill",    mood, Tense,  f.density = -0.16; f.vel = -16; f.swing = 0.25; f.leap = -0.08; f.sync = 0.08)
        T ("Poppy",    style, -1,    f.repeat = 0.25; f.stable = 0.15; f.tension = -0.2; f.sync = 0.12; f.density = 0.08; f.vel = 5)
        T ("Heavy",    style, -1,    f.reg = -12; f.octaves = 0.45; f.vel = 20; f.stable = 0.15; f.sync = -0.1)
        T ("Clean",    style, -1,    f.velVar = -7; f.swing = -1; f.sync = -0.2; f.stable = 0.2; f.ratchet = -0.5; f.leap = -0.05)
        T ("Funky",    style, -1,    f.sync = 0.5; f.gate = -0.42; f.swing = 0.35; f.velVar = 9; f.density = 0.05)
        T ("Trap",     style, -1,    f.ratchet = 0.2; f.tension = 0.2; f.density = -0.12; f.repeat = 0.2; f.sync = 0.15)
        T ("Jazzy",    style, -1,    f.swing = 0.7; f.leap = 0.12; f.stable = -0.25; f.sync = 0.2; f.velVar = 7; f.repeat = -0.2)
        T ("Retro",    style, -1,    f.gate = -0.4; f.velVar = -7; f.density = 0.18; f.repeat = 0.2; f.leap = 0.12; f.reg = 4)
        T ("Hypnotic", style, -1,    f.repeat = 0.5; f.leap = -0.14; f.density = 0.08; f.velVar = -3)
        T ("Quick",       motion, Slow,       f.speed = 1; f.density = 0.05)
        T ("Slow",        motion, Quick,      f.speed = -1; f.density = -0.05)
        T ("Long notes",  motion, ShortNotes, f.gate = 0.4; f.density = -0.24)
        T ("Short notes", motion, LongNotes,  f.gate = -0.55)
        T ("Sparse",      motion, Busy,       f.density = -0.34)
        T ("Busy",        motion, Sparse,     f.density = 0.3)
        T ("Smooth",      motion, Jumpy,      f.leap = -0.24; f.gate = 0.1)
        T ("Jumpy",       motion, Smooth,     f.leap = 0.4)
        T ("Rising",      motion, Falling,    f.slope = 1)
        T ("Falling",     motion, Rising,     f.slope = -1)
        T ("Arp 1: Up",       arp, -1, f.vel = 0)
        T ("Arp 2: Up/Down",  arp, -1, f.vel = 0)
        T ("Arp 3: Custom",   arp, -1, f.vel = 0)
        // Metalcore
        T ("Anthem lead",  core, -1, f.reg = 5; f.density = -0.12; f.gate = 0.12; f.leap = 0.06; f.tension = 0.15; f.stable = 0.2; f.repeat = 0.22; f.octaves = 0.35; f.vel = 14)
        T ("Breakdown",    core, -1, f.reg = -24; f.density = -0.04; f.gate = -0.5; f.sync = 0.4; f.pedal = 0.75; f.chug = 0.8; f.tension = 0.75; f.repeat = 0.25; f.stable = -0.3; f.vel = 22; f.velVar = -3)
        T ("Pedal riff",   core, -1, f.reg = -5; f.density = 0.26; f.gate = -0.1; f.pedal = 0.85; f.tension = 0.3; f.repeat = 0.2; f.sync = 0.05; f.vel = 12)
        T ("Industrial",   core, -1, f.reg = -7; f.density = 0.26; f.gate = -0.42; f.leap = -0.12; f.tension = 0.45; f.repeat = 0.35; f.pedal = 0.35; f.sync = -0.1; f.velVar = -5; f.vel = 8)
        T ("Ethereal",     core, -1, f.reg = 10; f.density = -0.26; f.gate = 0.15; f.leap = 0.22; f.harmony = 0.25; f.stable = -0.1; f.vel = -12)
        T ("Moody",        core, -1, f.reg = -3; f.density = -0.2; f.gate = 0.05; f.leap = -0.12; f.sync = 0.32; f.tension = 0.2; f.repeat = 0.2; f.vel = -12; f.velVar = 3)
        T ("Shred run",    core, -1, f.reg = 5; f.speed = 1; f.density = 0.3; f.run = 0.85; f.gate = 0.05; f.sync = -0.1; f.vel = 8)
        T ("Sickly sweet", core, -1, f.reg = 9; f.density = 0.06; f.gate = -0.4; f.leap = 0.2; f.sync = 0.1; f.tension = 0.6; f.stable = 0.1; f.repeat = 0.25; f.velVar = 2)
        #undef T
        return v;
    }();
    return t;
}

Mask toggleTrait (Mask mask, int t)
{
    const Mask bit = Mask (1) << t;
    if (mask & bit) return mask & ~bit;
    mask |= bit;
    const auto& tr = traits()[size_t (t)];
    if (tr.opposite >= 0) mask &= ~(Mask (1) << tr.opposite);
    if (tr.group == Group::arp)
        for (int a : { ArpUp, ArpUpDown, ArpCustom }) if (a != t) mask &= ~(Mask (1) << a);
    return mask;
}

Pattern generate (const Settings& s, uint64_t seed)
{
    Rng r (seed);
    const Feel f = combine (s.traits);
    const Tuning tn (s.key, s.scale);
    const double bar = s.beatsPerBar;
    const int bars = std::max (1, s.bars);

    double step = divisions()[size_t (s.division)].beats;
    if (f.speed > 0 && step * 0.5 >= 0.08) step *= 0.5;
    if (f.speed < 0 && step * 2 <= 4.0)    step *= 2;

    Pattern out;
    out.beatsPerBar = bar;
    out.lengthBeats = bar * bars;

    // One motif covers enough bars to hold a recognisable idea at this note rate.
    int unit = 1;
    while (unit * bar / step < 3.5 && unit < 4 && unit * 2 <= bars) unit *= 2;
    const double span = unit * bar;
    const auto steps = grid (span, step);

    const bool arp = has (s.traits, ArpUp) || has (s.traits, ArpUpDown) || has (s.traits, ArpCustom);
    const bool exact = has (s.traits, ArpCustom);
    const bool seventh = has (s.traits, Jazzy) || has (s.traits, Dreamy) || (arp && r.chance (0.25));

    auto prog = chooseProgression (f, s.traits, r);
    for (auto& d : prog) d = int (std::lround (d * tn.n / 7.0)) % tn.n;
    auto chordAt = [&] (double t) { return prog[size_t (int (t / bar + eps)) % prog.size()]; };

    static const std::vector<std::string> loose { "ABAC", "ABCA", "ABCD" }, normal { "ABAC", "AABA", "ABAB", "AABC" }, tight { "AAAB", "AABA", "AAAA" };
    const auto form = r.pick (f.repeat > 0.72 ? tight : f.repeat < 0.35 ? loose : normal);
    std::map<char, Motif> motifs;

    const int home = int (std::lround ((f.reg + 12 * s.octave) * tn.n / 12.0));
    const int cells = int (std::ceil (double (bars) / unit - eps));
    const int arpSpan = r.range (1, 2), arpShift = exact ? 0 : r.range (0, 2);
    const bool arpRestart = r.chance (0.5);
    int counter = 0, lastPitch = -1, same = 0;
    int lastBar = -1;

    for (int c = 0; c < cells; ++c)
    {
        const char id = c == cells - 1 && cells > 2 && form[size_t (c % 4)] != 'A' ? 'Z' : form[size_t (c % 4)];
        auto it = motifs.find (id);
        const bool repeated = it != motifs.end();
        if (! repeated) it = motifs.emplace (id, makeMotif (steps, span, bar, step, f, arp, exact, r)).first;
        Motif m = it->second;
        if (repeated && ! arp)
            for (auto& n : m) if (r.chance ((1.0 - f.repeat) * 0.3)) n.degree += n.run ? 0 : r.chance (0.5) ? 1 : -1;

        for (size_t i = 0; i < m.size(); ++i)
        {
            const double t = c * span + m[i].start;
            if (t >= out.lengthBeats - eps) break;
            const double w = weight (t, bar);
            const int chord = chordAt (t);
            const int shift = chord > tn.n / 2 ? chord - tn.n : chord;
            const int ramp = int (std::lround (f.slope * tn.n * 0.9 * (t / out.lengthBeats - 0.5)));
            const bool last = c == cells - 1 && i + 1 == m.size();
            int deg = 0;

            if (arp)
            {
                const int thisBar = int (t / bar + eps);
                if (thisBar != lastBar && arpRestart && ! exact) counter = 0;
                lastBar = thisBar;
                auto ch = tn.chord (chord, seventh);
                const int size = int (ch.size());
                auto tone = [&] (int k) { return shift + ch[size_t (k % size)] + tn.n * (k / size); };
                const int count = size * arpSpan + 1;
                int k = 0;
                if (exact)
                {
                    const int v = s.arpSteps[size_t (counter % std::max (1, s.arpLength))];
                    ++counter;
                    if (v <= 0) continue;
                    k = v - 1;
                }
                else if (has (s.traits, ArpUp)) k = counter++ % count;
                else { const int cycle = 2 * (count - 1); int x = counter++ % cycle; k = x < count ? x : cycle - x; }
                if (exact) // step value 1 is always the chord's root, moved only by whole octaves
                    deg = tn.n * int (std::lround (double (home + ramp) / tn.n)) + tone (k);
                else
                    deg = snapToChord (tn, home + ramp + tone (k + arpShift) - tn.n / 2, chord, seventh);
            }
            else if (m[i].pedal && ! last)
            {
                deg = tn.n * floorDiv (home, tn.n); // the key's root, held under whatever the chords do
                lastPitch = -1;
            }
            else
            {
                deg = home + ramp + m[i].degree + shift;
                if (last && f.tension < 0.6) deg = snapToChord (tn, deg, 0, false);
                else if (m[i].run ? w > 0.9 : w >= 0.6 && r.chance (f.stable)) deg = snapToChord (tn, deg, chord, seventh);
                else if (! m[i].run) deg = colour (tn, deg, f.tension, r);
                same = tn.pitch (deg) == lastPitch ? same + 1 : 0;
                if (same >= 2 && ! m[i].run && f.repeat < 0.9) { deg += r.chance (0.5) ? 1 : -1; same = 0; }
                lastPitch = tn.pitch (deg);
            }

            Note n;
            n.start = t; n.length = m[i].length; n.pitch = tn.pitch (deg);
            n.velocity = int (std::lround (f.vel + (w - 0.4) * 1.6 * (4 + f.velVar) + (r.unit() * 2 - 1) * f.velVar));

            if (f.ratchet > 0 && m[i].length >= 0.24 && w < 0.9 && r.chance (f.ratchet))
            {
                const double hit = std::min (step, 0.5);
                const int hits = hit >= 0.45 ? (r.chance (0.5) ? 4 : 3) : 2;
                for (int h = 0; h < hits; ++h)
                    out.notes.push_back ({ t + h * hit / hits, hit / hits * 0.8, n.pitch, n.velocity - 14 + h * 5 });
                continue;
            }
            out.notes.push_back (n);
            if (w >= 0.6 && r.chance (f.octaves)) out.notes.push_back ({ n.start, n.length, n.pitch - 12, n.velocity - 6 });
            if (! m[i].pedal && r.chance (f.harmony))
                out.notes.push_back ({ n.start, n.length, tn.pitch (snapToChord (tn, deg + (tn.n >= 7 ? 2 : 1), chord, seventh)), n.velocity - 14 });
        }
    }
    if (s.callResponse) callAndResponse (out, tn, f, arp, tn.pitch (tn.n * floorDiv (home, tn.n)), step, r);
    applySwing (out, step, f.swing);
    tidy (out, false);
    return out;
}

Pattern vary (const Pattern& src, const Settings& s, double amount, uint64_t seed)
{
    if (src.notes.empty() || amount <= 0) return src;
    Rng r (seed);
    const Feel f = combine (s.traits), base = combine (0);
    const Tuning tn (s.key, s.scale);
    const bool arp = has (s.traits, ArpUp) || has (s.traits, ArpUpDown) || has (s.traits, ArpCustom);

    // Notes that start together move together, so chords stay chords.
    std::vector<std::vector<Note>> groups;
    for (auto& n : src.notes)
    {
        if (groups.empty() || n.start - groups.back().front().start > 0.02) groups.emplace_back();
        groups.back().push_back (n);
    }
    bool mono = true;
    for (size_t i = 1; i < src.notes.size(); ++i)
        if (src.notes[i - 1].start + src.notes[i - 1].length > src.notes[i].start + 0.05) mono = false;

    auto move = [&] (std::vector<Note>& g, int d) { for (auto& n : g) n.pitch = tn.pitch (tn.nearest (n.pitch) + d); };

    // What the traits push towards, compared with a neutral setting.
    const double wPitch  = 4.0 + std::abs (f.slope) + 3 * std::max (0.0, f.leap - base.leap);
    const double wColour = 5 * std::abs (f.tension);
    const double wSplit  = std::max (0.25, 1.0 + 7 * (f.density - base.density) + 2 * (f.speed > 0) + 4 * f.ratchet) + (arp ? 5 : 0);
    const double wDrop   = std::max (0.2, 0.7 - 6 * (f.density - base.density) + 2 * (f.speed < 0));
    const double wLength = 1.0 + 6 * std::abs (f.gate - base.gate);
    const double wShift  = 0.5 + 4 * std::max (0.0, f.sync - base.sync);
    const double wOctave = 0.4 + 0.12 * std::abs (f.reg) + 2 * f.octaves;
    const double total = wPitch + wColour + wSplit + wDrop + wLength + wShift + wOctave;

    std::vector<Note> out;
    int changes = 0;
    auto mutate = [&] (size_t i)
    {
        auto g = groups[i];
        const double start = g.front().start, w = weight (start, src.beatsPerBar);
        const double next = i + 1 < groups.size() ? groups[i + 1].front().start : src.lengthBeats;
        double x = r.unit() * total;
        ++changes;

        if ((x -= wPitch) < 0)
        {
            const double progress = start / src.lengthBeats - 0.5;
            const double up = clampd (0.5 + 0.8 * f.slope * progress + 0.02 * f.reg, 0.1, 0.9);
            const int size = r.chance (f.leap) ? r.range (2, 4) : 1;
            move (g, r.chance (up) ? size : -size);
        }
        else if ((x -= wColour) < 0)
        {
            int best = 0; double bs = -9;
            const double* table = f.tension > 0 ? darkness : brightness;
            const int from = tn.nearest (g.front().pitch);
            for (int d : { -2, -1, 1, 2 })
            {
                const double sc = table[tn.interval (from + d)] + r.unit() * 0.3;
                if (sc > bs) { bs = sc; best = d; }
            }
            move (g, best);
        }
        else if ((x -= wSplit) < 0 && g.front().length >= 0.2)
        {
            const int parts = arp && g.front().length >= 0.9 ? 4 : f.ratchet > 0.1 && r.chance (0.5) ? 3 : 2;
            const auto ch = tn.chord (tn.nearest (g.front().pitch), false);
            auto whole = g;
            g.clear();
            for (int h = 0; h < parts; ++h)
                for (auto n : whole)
                {
                    n.length /= parts; n.start += h * n.length;
                    if (h > 0)
                    {
                        const int d = tn.nearest (n.pitch), size = int (ch.size());
                        if (arp)
                        {
                            int k = has (s.traits, ArpUpDown) && h == 3 ? 1 : h;
                            if (has (s.traits, ArpCustom)) k = std::max (0, s.arpSteps[size_t (h % std::max (1, s.arpLength))] - 1);
                            n.pitch = tn.pitch (d + ch[size_t (k % size)] + tn.n * (k / size));
                        }
                        else if (parts == 2 && r.chance (0.7)) n.pitch = tn.pitch (d + (r.chance (0.5) ? 1 : -1));
                        n.velocity -= 8;
                    }
                    g.push_back (n);
                }
        }
        else if ((x -= wDrop) < 0 && w < 0.9 && groups.size() > 4) return;
        else if ((x -= wLength) < 0)
        {
            // Don't sing through the breath between a call and its response
            const double room = src.phraseBeats > 0 && next - start - g.front().length > src.phraseBeats * 0.1 ? start + g.front().length : next;
            const double k = f.gate < base.gate - 0.05 ? 0.5 : f.gate > base.gate + 0.05 ? 2.0 : (r.chance (0.5) ? 0.6 : 1.5);
            for (auto& n : g) n.length = clampd (n.length * k, 0.06, std::max (0.06, k > 1 ? std::max (n.length, room - start) : n.length));
        }
        else if ((x -= wShift) < 0 && start > 0.2 && next - start > 0.2)
        {
            const double by = std::min (0.5, (next - start) * 0.5);
            for (auto& n : g) { n.start += by; n.length = std::max (0.06, n.length - by); }
        }
        else for (auto& n : g) n.pitch += f.reg < -1 ? -12 : f.reg > 1 ? 12 : (r.chance (0.5) ? 12 : -12);
        out.insert (out.end(), g.begin(), g.end());
    };

    const size_t forced = size_t (r.range (0, int (groups.size()) - 1)); // always change something
    for (size_t i = 0; i < groups.size(); ++i)
    {
        const double w = weight (groups[i].front().start, src.beatsPerBar);
        if (i == forced || r.chance (amount * (w > 0.9 ? 0.45 : 1.0))) mutate (i);
        else out.insert (out.end(), groups[i].begin(), groups[i].end());
    }

    Pattern p = src;
    p.notes = std::move (out);
    tidy (p, mono && f.octaves < 0.01);
    return p;
}

bool inScale (int pitch, int key, int scale)
{
    const auto& st = scales()[size_t (scale)].steps;
    return std::find (st.begin(), st.end(), (((pitch - key) % 12) + 12) % 12) != st.end();
}

double scaleFit (const Pattern& p, int key, int scale)
{
    double in = 0, all = 0;
    for (auto& n : p.notes) { all += n.length; if (inScale (n.pitch, key, scale)) in += n.length; }
    return all > 0 ? in / all : 1.0;
}

void detectKey (const Pattern& p, int& key, int& scale)
{
    if (p.notes.empty()) { key = 0; scale = 0; return; }
    // Krumhansl-Kessler key profiles by correlation, plus how much of the melody fits the scale
    // and whether it starts or ends on the root.
    static const double maj[12] { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 };
    static const double min[12] { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };
    double h[12] {}, mean = 0;
    for (auto& n : p.notes) h[n.pitch % 12] += n.length;
    for (double v : h) mean += v / 12;
    double var = 0;
    for (double v : h) var += (v - mean) * (v - mean);
    double best = -1.0e9;
    for (int sc = 0; sc < 2; ++sc)
        for (int k = 0; k < 12; ++k)
        {
            const double* prof = sc == 0 ? maj : min;
            double pm = 0, num = 0, den = 0;
            for (int i = 0; i < 12; ++i) pm += prof[i] / 12;
            for (int i = 0; i < 12; ++i) { num += (h[(i + k) % 12] - mean) * (prof[i] - pm); den += (prof[i] - pm) * (prof[i] - pm); }
            const double score = num / std::sqrt (den * std::max (1.0e-9, var)) + 3.0 * scaleFit (p, k, sc)
                               + (p.notes.front().pitch % 12 == k ? 0.1 : 0) + (p.notes.back().pitch % 12 == k ? 0.2 : 0);
            if (score > best) { best = score; key = k; scale = sc; }
        }
}
}
