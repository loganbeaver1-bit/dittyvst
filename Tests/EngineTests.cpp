#include "../Source/Engine.h"
#include <cmath>
#include <cstdio>
#include <functional>
#include <set>
using namespace ditty;
static int fails = 0, checks = 0;
static void check (bool ok, const char* what, const std::string& ctx = {}) { ++checks; if (! ok && ++fails < 25) std::printf ("FAIL %s %s\n", what, ctx.c_str()); }
static bool same (const Pattern& a, const Pattern& b)
{
    if (a.notes.size() != b.notes.size()) return false;
    for (size_t i = 0; i < a.notes.size(); ++i)
        if (a.notes[i].pitch != b.notes[i].pitch || a.notes[i].start != b.notes[i].start || a.notes[i].length != b.notes[i].length) return false;
    return true;
}
static void sound (const Pattern& p, const std::string& ctx)
{
    check (! p.notes.empty(), "not empty", ctx);
    double endOf[128] {};
    for (auto& n : p.notes)
    {
        check (n.start >= 0 && n.length > 0 && n.start + n.length <= p.lengthBeats + 1e-6, "inside pattern", ctx);
        check (n.pitch >= 24 && n.pitch <= 108 && n.velocity >= 1 && n.velocity <= 127, "midi range", ctx);
        check (n.start >= endOf[n.pitch] - 1e-6, "same-pitch overlap", ctx);
        endOf[n.pitch] = n.start + n.length;
    }
}
int main()
{
    uint64_t seed = 1;
    for (int sc = 0; sc < (int) scales().size(); ++sc)
        for (int dv = 0; dv < (int) divisions().size(); ++dv)
            for (int t = -1; t < numTraits; ++t)
                for (int k = 0; k < 6; ++k)
                {
                    Settings s; s.key = int (seed % 12); s.scale = sc; s.division = dv; s.octave = k % 5 - 2;
                    const int barsList[] { 8, 1, 2, 3, 16, 32 }; s.bars = barsList[k];
                    const double bpb[] { 4, 4, 3, 3.5, 4, 2.5 }; s.beatsPerBar = bpb[k];
                    if (t >= 0) s.traits = toggleTrait (0, t);
                    for (int e = 0; e < k; ++e) s.traits = toggleTrait (s.traits, int ((seed * 7 + e * 11) % numTraits));
                    ++seed;
                    auto ctx = std::string (scales()[sc].name) + " div " + divisions()[dv].name + " mask " + std::to_string (s.traits) + " bars " + std::to_string (s.bars);
                    auto p = generate (s, seed);
                    sound (p, ctx);
                    for (auto& n : p.notes) check (inScale (n.pitch, s.key, sc), "in scale", ctx);
                    check (same (p, generate (s, seed)), "repeatable", ctx);
                    if (p.notes.empty()) continue;
                    auto v = vary (p, s, 0.05 + 0.19 * k, seed);
                    sound (v, "vary " + ctx);
                    for (auto& n : v.notes) check (inScale (n.pitch, s.key, sc), "variation in scale", ctx);
                    check (v.lengthBeats == p.lengthBeats, "variation length", ctx);
                }

    // Do the traits audibly do what they say? Averages over 300 melodies each.
    auto avg = [] (uint32_t m, std::function<double (const Pattern&)> fn)
    { double a = 0; for (int i = 0; i < 300; ++i) { Settings s; s.traits = m; a += fn (generate (s, 9000 + i)); } return a / 300; };
    auto count = [] (const Pattern& p) { return double (p.notes.size()); };
    auto pitch = [] (const Pattern& p) { double a = 0; for (auto& n : p.notes) a += n.pitch; return a / p.notes.size(); };
    auto len   = [] (const Pattern& p) { double a = 0; for (auto& n : p.notes) a += n.length; return a / p.notes.size(); };
    auto vel   = [] (const Pattern& p) { double a = 0; for (auto& n : p.notes) a += n.velocity; return a / p.notes.size(); };
    auto jump  = [] (const Pattern& p) { double a = 0; for (size_t i = 1; i < p.notes.size(); ++i) a += std::abs (p.notes[i].pitch - p.notes[i-1].pitch); return a / p.notes.size(); };
    auto off   = [] (const Pattern& p) { double a = 0; for (auto& n : p.notes) a += std::fmod (n.start, 1.0) > 0.01; return a / p.notes.size(); };
    auto rise  = [] (const Pattern& p) { double a = 0, b = 0; int na = 0, nb = 0; for (auto& n : p.notes) if (n.start < p.lengthBeats / 2) { a += n.pitch; ++na; } else { b += n.pitch; ++nb; } return b / std::max (1, nb) - a / std::max (1, na); };
    std::printf ("%-16s notes pitch length  vel  jump offbeat rise\n", "trait");
    std::set<std::string> rows;
    for (int t = -1; t < numTraits; ++t)
    {
        uint32_t m = t < 0 ? 0 : 1u << t; char row[128];
        std::snprintf (row, sizeof row, "%5.1f %5.1f %5.2f %5.1f %5.2f %5.2f %6.2f", avg (m, count), avg (m, pitch), avg (m, len), avg (m, vel), avg (m, jump), avg (m, off), avg (m, rise));
        std::printf ("%-16s %s\n", t < 0 ? "(none)" : traits()[t].name, row);
        check (rows.insert (row).second, "trait has an effect", t < 0 ? "none" : traits()[t].name);
    }
    auto bit = [] (int t) { return 1u << t; };
    check (avg (bit (Dark), pitch) < avg (bit (Light), pitch) - 8, "dark lower than light");
    check (avg (bit (Quick), count) > 2.5 * avg (bit (Slow), count), "quick busier than slow");
    check (avg (bit (LongNotes), len) > 2.5 * avg (bit (ShortNotes), len), "long vs short");
    check (avg (bit (Busy), count) > 1.5 * avg (bit (Sparse), count), "busy vs sparse");
    check (avg (bit (Jumpy), jump) > 1.4 * avg (bit (Smooth), jump), "jumpy vs smooth");
    check (avg (bit (Rising), rise) > 2 && avg (bit (Falling), rise) < -2, "rising / falling");
    check (avg (bit (Funky), off) > avg (bit (Clean), off) + 0.1, "funky off the beat");

    { std::set<std::string> u; Settings s; for (int i = 0; i < 1000; ++i) { std::string k; for (auto& n : generate (s, i).notes) k += std::to_string (n.pitch) + "@" + std::to_string (n.start) + " "; u.insert (k); }
      std::printf ("unique melodies out of 1000: %zu\n", u.size()); check (u.size() > 995, "variety"); }

    // Slight really means slight.
    for (double amt : { 0.1, 0.25, 0.5, 1.0 })
    {
        double kept = 0;
        for (int i = 0; i < 300; ++i)
        {
            Settings s; auto p = generate (s, i), v = vary (p, s, amt, i + 5000); check (! same (p, v), "variation differs");
            int k = 0; for (auto& a : p.notes) for (auto& b : v.notes) if (a.pitch == b.pitch && std::abs (a.start - b.start) < 1e-6) { ++k; break; }
            kept += double (k) / p.notes.size();
        }
        std::printf ("variation %3.0f%%: %.0f%% of notes unchanged\n", amt * 100, kept / 3);
    }
    int right = 0, exact = 0;
    for (int i = 0; i < 240; ++i) { Settings s; s.key = i % 12; s.scale = (i / 12) % 2; int k, sc; detectKey (generate (s, i), k, sc); right += scaleFit (generate (s, i), k, sc) > 0.95; exact += k == s.key && sc == s.scale; }
    check (right > 230, "key detection");
    std::printf ("key detection fits the melody: %d/240, exact root and mode: %d/240\n", right, exact);
    check (toggleTrait (1u << Quick, Slow) == 1u << Slow && toggleTrait (1u << ArpUp, ArpCustom) == 1u << ArpCustom, "opposites clear");
    { Settings s; s.traits = 1u << ArpCustom; s.arpLength = 4; s.arpSteps = { 1, 0, 2, 3 }; auto p = generate (s, 3);
      for (auto& n : p.notes) check (std::fabs (std::fmod (n.start, 2.0) - 0.5) > 1e-6, "custom arp rest honoured");
      check (p.notes[0].pitch % 12 == 0 && p.notes[0].start == 0, "custom arp step 1 is the root");
      check (p.notes.size() == 48, "custom arp plays every step", std::to_string (p.notes.size())); }
    std::printf ("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}
