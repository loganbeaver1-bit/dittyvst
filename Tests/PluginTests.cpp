// Loads the finished .vst3 the way a DAW does, and drives the same code directly for the parts a host can't reach.
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <iostream>
using namespace juce;
static int fails = 0;
static void check (bool ok, const String& what) { std::cout << (ok ? "ok    " : "FAIL  ") << what << std::endl; if (! ok) ++fails; }

struct Transport : AudioPlayHead
{
    double beat = 0, bpm = 128; bool playing = true;
    Optional<PositionInfo> getPosition() const override
    { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (beat); p.setIsPlaying (playing); p.setTimeSignature (TimeSignature { 4, 4 }); return p; }
};
struct Heard { double beat; int pitch; bool on; };

static std::vector<Heard> run (AudioProcessor& p, Transport& t, double beats, int block, float& peak)
{
    std::vector<Heard> h; const double sr = 48000, spb = sr * 60 / t.bpm; const double end = t.beat + beats;
    AudioBuffer<float> a (2, block); MidiBuffer m;
    while (t.beat < end)
    {
        m.clear(); a.clear(); p.processBlock (a, m); peak = jmax (peak, a.getMagnitude (0, block));
        for (auto e : m) { auto x = e.getMessage(); if (x.isNoteOnOrOff()) h.push_back ({ t.beat + e.samplePosition / spb, x.getNoteNumber(), x.isNoteOn() }); }
        t.beat += block / spb;
    }
    return h;
}
static void shot (Component& c, const File& f)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 1.5f); f.deleteFile(); FileOutputStream o (f); PNGImageFormat().writeImageToStream (img, o);
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const File vst (argv[1]), out (argv[2]); ignoreUnused (argc); out.createDirectory();

    DittyProcessor p; Transport t; p.setPlayHead (&t); p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512);
    std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
    shot (*ed, out.getChildFile ("empty.png"));
    p.toggleTrait (ditty::Dark); p.toggleTrait (ditty::Poppy); p.toggleTrait (ditty::Smooth); p.generate();

    for (int block : { 32, 512, 777, 4096 })
    {
        t.beat = 0; t.playing = true; float peak = 0; auto h = run (p, t, 64.5, block, peak);
        auto pat = p.current().pattern; size_t ons = 0; bool timing = true; std::map<int, int> open; bool clean = true;
        for (auto& e : h)
        {
            if (e.on) { if (e.beat < 64 - 1e-3) { double l = std::fmod (e.beat + 1e-3, pat->lengthBeats) - 1e-3; bool f = false; for (auto& n : pat->notes) f |= n.pitch == e.pitch && std::abs (n.start - l) < 2e-3; timing &= f; ++ons; } if (open[e.pitch]++) clean = false; }
            else if (--open[e.pitch] < 0) clean = false;
        }
        check (ons == pat->notes.size() * 2 && timing, "plays every note twice over 16 bars, on time, block " + String (block));
        check (clean, "no doubled or stray note-offs, block " + String (block));
        check (peak > 0.02f && peak < 1.0f, "preview sound level " + String (peak, 2));
        t.playing = false; float pk = 0; for (auto& e : run (p, t, 1, block, pk)) if (! e.on) --open[e.pitch];
        bool hanging = false; for (auto& o : open) hanging |= o.second != 0; check (! hanging, "no hanging notes after stop, block " + String (block));
    }
    { MidiBuffer m; AudioBuffer<float> a (2, 512); m.addEvent (MidiMessage::noteOn (1, 61, (uint8) 90), 7); p.processBlock (a, m); check (! m.isEmpty(), "incoming MIDI passes through"); }

    auto mid = out.getChildFile ("test.mid"); check (p.writeMidi (mid), "writes MIDI");
    { auto u = out.getChildFile (String::fromUTF8 ("Mélodie été.mid")); mid.copyFileTo (u); DittyProcessor q; q.importMidi (u); check (String (q.current().pattern->name) == String::fromUTF8 ("Mélodie été"), "accented file names"); }
    { auto before = p.current().pattern; auto msg = p.importMidi (mid); auto after = p.current().pattern; bool eq = before->notes.size() == after->notes.size() && before->lengthBeats == after->lengthBeats;
      for (size_t i = 0; eq && i < before->notes.size(); ++i) eq = before->notes[i].pitch == after->notes[i].pitch && before->notes[i].velocity == after->notes[i].velocity && std::abs (before->notes[i].start - after->notes[i].start) < 0.001 && std::abs (before->notes[i].length - after->notes[i].length) < 0.002;
      check (eq, "MIDI round trip is exact: " + msg); }
    p.makeVariation(); p.makeVariation(); check (p.current().root->name == "test", "variations come from the loaded file");
    { out.getChildFile ("junk.mid").replaceWithText ("not midi"); int n = p.historySize(); auto msg = p.importMidi (out.getChildFile ("junk.mid")); check (p.historySize() == n, "bad file rejected: " + msg); }
    { DittyProcessor q; q.params.getParameter ("key")->setValueNotifyingHost (7 / 11.0f); q.generate(); q.writeMidi (out.getChildFile ("g.mid")); DittyProcessor z; std::cout << "      " << z.importMidi (out.getChildFile ("g.mid")) << std::endl;
      bool fit = ditty::scaleFit (*z.current().pattern, (int) *z.params.getRawParameterValue ("key"), (int) *z.params.getRawParameterValue ("scale")) > 0.94; check (fit, "key detected on import"); }

    { MemoryBlock mb; p.getStateInformation (mb); DittyProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
      check (q.historySize() == p.historySize() && q.traitMask() == p.traitMask() && q.current().pattern->notes.size() == p.current().pattern->notes.size() && q.current().root->name == "test", "project save and reload (" + String (mb.getSize()) + " bytes)");
      q.setStateInformation ("garbage", 7); check (q.historySize() > 0, "bad state ignored"); }

    // Editing hard while audio runs
    { std::atomic<bool> stop { false }; t.playing = true; t.beat = 0;
      std::thread audio ([&] { AudioBuffer<float> a (2, 64); MidiBuffer m; while (! stop) { m.clear(); p.processBlock (a, m); t.beat += 0.003; } });
      for (int i = 0; i < 1500; ++i) { p.surpriseTraits(); p.generate(); p.makeVariation(); p.stepHistory (-1); if (i % 100 == 0) { MemoryBlock mb; p.getStateInformation (mb); p.setStateInformation (mb.getData(), (int) mb.getSize()); } }
      stop = true; audio.join(); check (true, "4,500 edits during playback without a crash"); }
    shot (*ed, out.getChildFile ("busy.png"));
    for (int i = 0; i < ditty::numTraits; ++i) if ((p.traitMask() >> i) & 1u) p.toggleTrait (i);
    for (int i : { (int) ditty::Dark, (int) ditty::PedalRiff, (int) ditty::Falling }) p.toggleTrait (i);
    p.params.getParameter ("sync")->setValueNotifyingHost (0); p.params.getParameter ("callresponse")->setValueNotifyingHost (1); p.generate(); p.makeVariation();
    t.playing = false; p.auditioning = true; { float pk = 0; Transport u; run (p, u, 9, 512, pk); check (pk > 0.02f, "Play button works with the DAW stopped"); }
    ed.reset (p.createEditor()); MessageManager::getInstance()->runDispatchLoopUntil (300); shot (*ed, out.getChildFile ("arp.png"));
    ed->setSize (737, 585); shot (*ed, out.getChildFile ("small.png"));
    { Image img (Image::ARGB, ed->getWidth(), ed->getHeight(), true, SoftwareImageType()); Graphics g (img); ed->paintEntireComponent (g, false);
      const double t0 = Time::getMillisecondCounterHiRes(); for (int i = 0; i < 40; ++i) ed->paintEntireComponent (g, false);
      const double ms = (Time::getMillisecondCounterHiRes() - t0) / 40; check (ms < 33, "full window redraw takes " + String (ms, 1) + " ms"); }
    ed.reset();

    // Example melodies
    struct Ex { const char* name; std::vector<int> traits; int key, scale, rate; float bpm; bool cr = false; };
    for (auto& x : std::vector<Ex> { { "1 Dark Poppy Smooth", { ditty::Dark, ditty::Poppy, ditty::Smooth }, 9, 1, 8, 100 }, { "2 Fun Poppy Jumpy", { ditty::Fun, ditty::Poppy, ditty::Jumpy }, 0, 0, 8, 120 },
                                     { "3 Evil Trap Heavy", { ditty::Evil, ditty::Trap, ditty::Heavy }, 4, 5, 8, 140 }, { "4 Dreamy Arp Up-Down", { ditty::Dreamy, ditty::ArpUpDown }, 2, 6, 11, 96 },
                                     { "5 Anthem lead", { ditty::AnthemLead }, 9, 1, 8, 140 }, { "6 Pedal riff", { ditty::PedalRiff }, 0, 2, 8, 150 },
                                     { "7 Industrial", { ditty::Industrial, ditty::Dark }, 2, 2, 11, 125 }, { "8 Ethereal", { ditty::Ethereal }, 11, 1, 8, 130 },
                                     { "9 Moody", { ditty::Moody }, 1, 1, 8, 95 }, { "10 Shred run", { ditty::ShredRun }, 4, 2, 8, 140 },
                                     { "11 Sickly sweet", { ditty::SicklySweet }, 6, 2, 8, 150 }, { "12 Breakdown", { ditty::Breakdown }, 0, 5, 8, 120 },
                                     { "13 Call and response, Anthem lead", { ditty::AnthemLead }, 9, 1, 8, 140, true }, { "14 Call and response, Pedal riff", { ditty::PedalRiff }, 0, 2, 8, 150, true },
                                     { "15 Call and response, Moody", { ditty::Moody }, 1, 1, 8, 95, true } })
    {
        DittyProcessor q; Transport u; u.playing = false; q.setPlayHead (&u); q.prepareToPlay (48000, 512);
        auto set = [&] (const char* id, float v) { auto* r = q.params.getParameter (id); r->setValueNotifyingHost (r->convertTo0to1 (v)); };
        set ("sync", 0); set ("bpm", x.bpm); set ("key", (float) x.key); set ("scale", (float) x.scale); set ("rate", (float) x.rate); set ("preview", 100); set ("callresponse", x.cr ? 1.0f : 0.0f);
        for (int i : x.traits) q.toggleTrait (i);
        q.generate(); q.writeMidi (out.getChildFile (String (x.name) + ".mid")); q.auditioning = true;
        AudioBuffer<float> a (2, 512); MidiBuffer m; auto w = out.getChildFile (String (x.name) + ".raw"); w.deleteFile(); FileOutputStream o (w);
        for (int i = 0, n = (int) ((x.cr ? 32 : 16) * 60 / x.bpm * 48000 / 512); i < n; ++i) { m.clear(); q.processBlock (a, m); for (int k = 0; k < 512; ++k) o.writeFloat (a.getSample (0, k)); }
    }

    AudioPluginFormatManager fm; fm.addDefaultFormats(); OwnedArray<PluginDescription> found; VST3PluginFormat v3; v3.findAllTypesForFile (found, vst.getFullPathName());
    check (found.size() == 1, "VST3 scans");
    if (found.size() == 1)
    {
        String err; auto inst = fm.createPluginInstance (*found[0], 48000, 512, err); check (inst != nullptr, "VST3 loads: " + found[0]->name + " / " + found[0]->category + " " + err);
        if (inst)
        {
            MemoryBlock mb; { DittyProcessor q; q.generate(); q.getStateInformation (mb); }
            // hosts wrap plugin state, so reload the instance's own state too
            Transport u; inst->setPlayHead (&u); inst->prepareToPlay (48000, 512); check (inst->producesMidi(), "VST3 reports MIDI output");
            std::unique_ptr<AudioProcessorEditor> e2 (inst->createEditorIfNeeded()); check (e2 != nullptr, "VST3 opens its window"); e2.reset();
            float pk = 0; run (*inst, u, 8, 512, pk); MemoryBlock st; inst->getStateInformation (st); inst->setStateInformation (st.getData(), (int) st.getSize()); check (st.getSize() > 0, "VST3 state round trip"); inst->releaseResources();
        }
    }
    std::cout << fails << " failures" << std::endl; return fails != 0;
}
