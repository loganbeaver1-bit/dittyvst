#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;
namespace
{
constexpr int midiChannel = 1, maxHistory = 32, ticks = 960;

AudioProcessorValueTreeState::ParameterLayout layout()
{
    StringArray keys, scaleNames, rates;
    for (int i = 0; i < 12; ++i) keys.add (ditty::keyName (i));
    for (auto& s : ditty::scales()) scaleNames.add (s.name);
    for (auto& d : ditty::divisions()) rates.add (d.name);

    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "sync", 1 }, "Tempo from DAW", true));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "bpm", 1 }, "Manual tempo", NormalisableRange<float> (30.0f, 300.0f, 0.1f), 120.0f));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "rate", 1 }, "Note rate", rates, ditty::defaultDivision));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "bars", 1 }, "Bars", 1, 32, 8));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Key", keys, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Scale", scaleNames, 1));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "octave", 1 }, "Octave", -2, 2, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "amount", 1 }, "Variation amount", NormalisableRange<float> (5.0f, 100.0f, 1.0f), 25.0f));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "follow", 1 }, "Play with DAW", true));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "callresponse", 1 }, "Call and response", false));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "preview", 1 }, "Preview sound", NormalisableRange<float> (0.0f, 100.0f, 1.0f), 60.0f));
    return l;
}

ValueTree toTree (const ditty::Pattern& p, const Identifier& type)
{
    String notes;
    for (auto& n : p.notes) notes << String (n.start, 6) << ' ' << String (n.length, 6) << ' ' << n.pitch << ' ' << n.velocity << ' ';
    return ValueTree (type, { { "name", String (p.name) }, { "length", p.lengthBeats }, { "bar", p.beatsPerBar }, { "phrase", p.phraseBeats }, { "notes", notes } });
}

std::shared_ptr<const ditty::Pattern> fromTree (const ValueTree& t)
{
    auto p = std::make_shared<ditty::Pattern>();
    p->name = t["name"].toString().toStdString();
    p->lengthBeats = jlimit (0.5, 2048.0, (double) t.getProperty ("length", 32.0));
    p->beatsPerBar = jlimit (0.5, 32.0, (double) t.getProperty ("bar", 4.0));
    const double phrase = t.getProperty ("phrase", 0.0);
    p->phraseBeats = phrase >= 0.25 && phrase <= p->lengthBeats ? phrase : 0.0;
    auto w = StringArray::fromTokens (t["notes"].toString(), " ", {});
    w.removeEmptyStrings();
    for (int i = 0; i + 3 < w.size(); i += 4)
    {
        ditty::Note n { w[i].getDoubleValue(), w[i + 1].getDoubleValue(), jlimit (0, 127, w[i + 2].getIntValue()), jlimit (1, 127, w[i + 3].getIntValue()) };
        if (n.start >= 0 && n.start < p->lengthBeats && n.length > 0) p->notes.push_back (n);
    }
    return p;
}
}

DittyProcessor::DittyProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Preview", AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "params", layout())
{
    random.setSeedRandomly();
    generated.ensureSize (8192);
}

// ---------------------------------------------------------------- settings and history

ditty::Settings DittyProcessor::settings() const
{
    ditty::Settings s;
    s.key = choice ("key"); s.scale = choice ("scale"); s.bars = choice ("bars");
    s.division = choice ("rate"); s.octave = choice ("octave");
    s.beatsPerBar = choice ("sync") ? hostBeatsPerBar.load() : 4.0;
    s.callResponse = choice ("callresponse") != 0;
    const ScopedLock sl (modelLock);
    s.traits = mask; s.arpSteps = arp; s.arpLength = arpLen;
    return s;
}

void DittyProcessor::setParam (const char* id, float v)
{
    auto* p = params.getParameter (id);
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 (v));
    p->endChangeGesture();
}

void DittyProcessor::publish()
{
    PatternPtr next;
    {
        const ScopedLock sl (modelLock);
        if (isPositiveAndBelow (position, (int) history.size())) next = history[(size_t) position].pattern;
    }
    {
        const SpinLock::ScopedLockType sl (playLock);
        std::swap (playing, next);
        ++playingId;
    }
    ++version; // the old pattern is freed here, off the audio thread
}

void DittyProcessor::push (Entry e)
{
    {
        const ScopedLock sl (modelLock);
        history.push_back (std::move (e));
        while ((int) history.size() > maxHistory) history.pop_front();
        position = (int) history.size() - 1;
    }
    publish();
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

void DittyProcessor::generate()
{
    auto p = std::make_shared<ditty::Pattern> (ditty::generate (settings(), (uint64_t) random.nextInt64()));
    {
        const ScopedLock sl (modelLock);
        p->name = "Melody " + std::to_string (++melodyCount);
        variationCount = 0;
    }
    push ({ p, p });
}

void DittyProcessor::makeVariation()
{
    auto e = current();
    if (e.root == nullptr) return;
    auto p = std::make_shared<ditty::Pattern> (ditty::vary (*e.root, settings(), *params.getRawParameterValue ("amount") / 100.0, (uint64_t) random.nextInt64()));
    {
        const ScopedLock sl (modelLock);
        p->name = e.root->name + " var " + std::to_string (++variationCount);
    }
    push ({ p, e.root });
}

void DittyProcessor::stepHistory (int delta)
{
    {
        const ScopedLock sl (modelLock);
        if (history.empty()) return;
        position = jlimit (0, (int) history.size() - 1, position + delta);
    }
    publish();
}

void DittyProcessor::toggleTrait (int t)
{
    { const ScopedLock sl (modelLock); mask = ditty::toggleTrait (mask, t); }
    ++version;
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

void DittyProcessor::surpriseTraits()
{
    {
        const ScopedLock sl (modelLock);
        mask = 0;
        const int first[] { ditty::Dark, ditty::Poppy, ditty::Quick }, last[] { ditty::Chill, ditty::Hypnotic, ditty::Falling };
        for (int g = 0; g < 3; ++g) // one or two moods, one style, up to two kinds of motion
            for (int i = g == 1 ? 1 : random.nextInt ({ g == 0 ? 1 : 0, 3 }); --i >= 0;)
            {
                const int t = random.nextInt ({ first[g], last[g] + 1 });
                if (((mask >> t) & 1u) == 0) mask = ditty::toggleTrait (mask, t);
            }
        if (random.nextInt (3) == 0) mask = ditty::toggleTrait (mask, random.nextInt ({ ditty::AnthemLead, ditty::numTraits }));
        if (random.nextInt (4) == 0) mask = ditty::toggleTrait (mask, ditty::ArpUp + random.nextInt (3));
    }
    ++version;
}

void DittyProcessor::setArp (std::array<int, ditty::maxArpSteps> steps, int length)
{
    { const ScopedLock sl (modelLock); arp = steps; arpLen = jlimit (2, ditty::maxArpSteps, length); }
    ++version;
}

DittyProcessor::Entry DittyProcessor::current() const
{
    const ScopedLock sl (modelLock);
    return isPositiveAndBelow (position, (int) history.size()) ? history[(size_t) position] : Entry {};
}
int DittyProcessor::historyIndex() const { const ScopedLock sl (modelLock); return position; }
int DittyProcessor::historySize() const  { const ScopedLock sl (modelLock); return (int) history.size(); }
ditty::Mask DittyProcessor::traitMask() const { const ScopedLock sl (modelLock); return mask; }
std::array<int, ditty::maxArpSteps> DittyProcessor::arpSteps() const { const ScopedLock sl (modelLock); return arp; }
int DittyProcessor::arpLength() const { const ScopedLock sl (modelLock); return arpLen; }

// ---------------------------------------------------------------- MIDI files

String DittyProcessor::suggestedFileName() const
{
    auto e = current();
    if (e.pattern == nullptr) return "Ditty.mid";
    // '#' is legal but upsets some hosts' drag handling, so C# is written Cs
    auto key = String (ditty::keyName (choice ("key"))).replace ("#", "s");
    auto name = "Ditty " + String (e.pattern->name) + " " + key + " " + ditty::scales()[(size_t) choice ("scale")].name;
    return File::createLegalFileName (name) + ".mid";
}

bool DittyProcessor::writeMidi (const File& file) const
{
    auto p = current().pattern;
    if (p == nullptr) return false;
    MidiMessageSequence track;
    track.addEvent (MidiMessage::textMetaEvent (3, String (p->name)), 0);
    // Tempo is only written in manual mode; otherwise the DAW may offer to overwrite the project's tempo.
    if (choice ("sync") == 0)
        track.addEvent (MidiMessage::tempoMetaEvent (roundToInt (60000000.0 / *params.getRawParameterValue ("bpm"))), 0);
    if (std::abs (p->beatsPerBar - 4.0) > 0.001)
    {
        const bool whole = std::abs (p->beatsPerBar - std::round (p->beatsPerBar)) < 0.001;
        track.addEvent (MidiMessage::timeSignatureMetaEvent (roundToInt (p->beatsPerBar * (whole ? 1 : 2)), whole ? 4 : 8), 0);
    }
    for (auto& n : p->notes)
    {
        const double on = std::round (n.start * ticks), off = jmax (on + 1.0, std::round ((n.start + n.length) * ticks));
        track.addEvent (MidiMessage::noteOn (midiChannel, n.pitch, (uint8) n.velocity), on);
        track.addEvent (MidiMessage::noteOff (midiChannel, n.pitch), off);
    }
    track.sort();
    track.updateMatchedPairs();
    track.addEvent (MidiMessage::endOfTrack(), p->lengthBeats * ticks); // keeps the clip exactly N bars long
    MidiFile mf;
    mf.setTicksPerQuarterNote (ticks);
    mf.addTrack (track);

    TemporaryFile temp (file);
    {
        FileOutputStream out (temp.getFile());
        if (! out.openedOk() || ! mf.writeTo (out, 0)) return false;
    }
    return temp.overwriteTargetFileWithTemporary();
}

File DittyProcessor::writeDragFile() const
{
    auto dir = File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Ditty").getChildFile ("Dragged MIDI");
    if (! dir.createDirectory()) dir = File::getSpecialLocation (File::tempDirectory);
    auto base = suggestedFileName().dropLastCharacters (4);
    auto file = dir.getNonexistentChildFile (base, ".mid", false);
    return writeMidi (file) ? file : File();
}

String DittyProcessor::importMidi (const File& file)
{
    MidiFile mf;
    FileInputStream in (file);
    if (! in.openedOk() || ! mf.readFrom (in)) return "Couldn't read " + file.getFileName() + ". Is it a MIDI file?";
    if (mf.getTimeFormat() <= 0) return "This file uses SMPTE timing, which Ditty can't read. Re-export it from your DAW.";

    const double tpq = mf.getTimeFormat();
    auto p = std::make_shared<ditty::Pattern>();
    bool gotSignature = false;
    for (int t = 0; t < mf.getNumTracks(); ++t)
    {
        MidiMessageSequence seq (*mf.getTrack (t));
        seq.updateMatchedPairs();
        for (auto* e : seq)
        {
            auto& m = e->message;
            if (m.isTimeSignatureMetaEvent() && ! gotSignature)
            {
                int num = 4, den = 4;
                m.getTimeSignatureInfo (num, den);
                if (num > 0 && den > 0) p->beatsPerBar = num * 4.0 / den;
                gotSignature = true;
            }
            if (! m.isNoteOn() || m.getChannel() == 10) continue; // channel 10 is drums
            const double on = m.getTimeStamp() / tpq, off = e->noteOffObject != nullptr ? e->noteOffObject->message.getTimeStamp() / tpq : on + 0.5;
            p->notes.push_back ({ on, jmax (0.02, off - on), m.getNoteNumber(), m.getVelocity() });
        }
    }
    if (p->notes.empty()) return file.getFileName() + " has no melodic notes in it.";
    std::sort (p->notes.begin(), p->notes.end(), [] (auto& a, auto& b) { return std::make_pair (a.start, a.pitch) < std::make_pair (b.start, b.pitch); });

    // Drop whole empty bars at the front, then round the end up to a full bar.
    const double bar = p->beatsPerBar, skip = std::floor (p->notes.front().start / bar + 0.01) * bar, limit = 128 * bar;
    double end = 0;
    for (auto& n : p->notes) { n.start = jmax (0.0, n.start - skip); }
    const bool tooLong = p->notes.back().start >= limit;
    p->notes.erase (std::remove_if (p->notes.begin(), p->notes.end(), [&] (auto& n) { return n.start >= limit; }), p->notes.end());
    for (auto& n : p->notes) end = jmax (end, n.start + n.length);
    p->lengthBeats = jlimit (bar, limit, std::ceil (end / bar - 0.05) * bar);
    for (auto& n : p->notes) n.length = jmin (n.length, p->lengthBeats - n.start);
    p->notes.erase (std::remove_if (p->notes.begin(), p->notes.end(), [] (auto& n) { return n.length <= 0; }), p->notes.end());
    p->name = file.getFileNameWithoutExtension().toStdString();

    String message = "Loaded " + file.getFileName();
    if (ditty::scaleFit (*p, choice ("key"), choice ("scale")) < 0.95)
    {
        int key = 0, scale = 0;
        ditty::detectKey (*p, key, scale);
        setParam ("key", (float) key);
        setParam ("scale", (float) scale);
        message << ". Sounds like " << ditty::keyName (key) << " " << ditty::scales()[(size_t) scale].name << ", so I set that. Change it if it's wrong";
    }
    if (tooLong) message << ". Only the first 128 bars were kept";
    { const ScopedLock sl (modelLock); variationCount = 0; }
    push ({ p, p });
    return message + ".";
}

// ---------------------------------------------------------------- audio thread

void DittyProcessor::prepareToPlay (double sampleRate, int)
{
    rate = sampleRate;
    for (auto& s : sounding) s = {};
    for (auto& v : voices) v = {};
    wasRunning = false;
    expectedBeat = -1;
}

bool DittyProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    auto out = l.getMainOutputChannelSet();
    return out == AudioChannelSet::stereo() || out == AudioChannelSet::mono() || out.isDisabled();
}

void DittyProcessor::allNotesOff (int sample)
{
    for (auto& s : sounding)
        if (s.pitch >= 0) { generated.addEvent (MidiMessage::noteOff (midiChannel, s.pitch), sample); s.pitch = -1; }
}

void DittyProcessor::startNote (const ditty::Note& n, int sample, double samplesPerBeat)
{
    Sounding* slot = nullptr;
    for (auto& s : sounding)
    {
        if (s.pitch == n.pitch) { generated.addEvent (MidiMessage::noteOff (midiChannel, s.pitch), jmin (sample, (int) s.samplesLeft)); s.pitch = -1; }
        if (s.pitch < 0 && slot == nullptr) slot = &s;
    }
    if (slot == nullptr) return;
    generated.addEvent (MidiMessage::noteOn (midiChannel, n.pitch, (uint8) n.velocity), sample);
    slot->pitch = n.pitch;
    slot->samplesLeft = sample + jmax (1.0, n.length * samplesPerBeat); // counted from the start of this block
}

void DittyProcessor::processBlock (AudioBuffer<float>& audio, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    audio.clear();
    generated.clear();
    const int samples = audio.getNumSamples();

    const bool sync = *params.getRawParameterValue ("sync") > 0.5f, follow = *params.getRawParameterValue ("follow") > 0.5f;
    double bpm = *params.getRawParameterValue ("bpm"), hostBeat = 0;
    bool hostPlaying = false, haveHostBeat = false;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            if (sync) if (auto b = pos->getBpm()) if (*b > 1.0) bpm = *b;
            if (auto q = pos->getPpqPosition()) { hostBeat = *q; haveHostBeat = true; }
            if (auto ts = pos->getTimeSignature()) if (ts->numerator > 0 && ts->denominator > 0) hostBeatsPerBar = ts->numerator * 4.0 / ts->denominator;
            hostPlaying = pos->getIsPlaying();
        }
    shownBpm = bpm;

    const double samplesPerBeat = rate * 60.0 / bpm, blockBeats = samples / samplesPerBeat;
    const bool onTimeline = sync && follow && hostPlaying && haveHostBeat;
    const bool running = onTimeline || auditioning.load();
    if (! running) freeBeat = 0;
    const double beat = onTimeline ? hostBeat : freeBeat;

    if (samples > 0)
    {
        const SpinLock::ScopedTryLockType lock (playLock);
        if (lock.isLocked())
        {
            const auto* p = playing.get();
            // Stop hanging notes on stop, on a new melody, and when the DAW jumps or loops.
            if (playingId != lastPlayingId || running != wasRunning || (running && expectedBeat >= 0 && std::abs (beat - expectedBeat) > 0.01)) allNotesOff (0);
            lastPlayingId = playingId;

            if (running && p != nullptr && beat + blockBeats > 0)
            {
                const double len = p->lengthBeats;
                for (double from = jmax (0.0, beat), end = beat + blockBeats; from < end - 1.0e-9;)
                {
                    const double lap = std::floor (from / len + 1.0e-9) * len, local = jmax (0.0, from - lap), localEnd = jmin (len, end - lap);
                    auto it = std::lower_bound (p->notes.begin(), p->notes.end(), local - 1.0e-9, [] (auto& n, double t) { return n.start < t; });
                    for (; it != p->notes.end() && it->start < localEnd - 1.0e-9; ++it)
                        startNote (*it, jlimit (0, samples - 1, (int) ((lap + it->start - beat) * samplesPerBeat)), samplesPerBeat);
                    from = lap + localEnd;
                }
                shownBeat = std::fmod (jmax (0.0, beat), len);
            }
            else shownBeat = -1;

            for (auto& s : sounding)
                if (s.pitch >= 0 && s.samplesLeft < samples)
                {
                    generated.addEvent (MidiMessage::noteOff (midiChannel, s.pitch), jlimit (0, samples - 1, (int) s.samplesLeft));
                    s.pitch = -1;
                }
                else s.samplesLeft -= samples;
        }
    }
    wasRunning = running;
    expectedBeat = running ? beat + blockBeats : -1;
    if (running && ! onTimeline) freeBeat = beat + blockBeats;
    else if (onTimeline) freeBeat = 0;

    renderPreview (audio, *params.getRawParameterValue ("preview") / 100.0f);
    midi.addEvents (generated, 0, samples, 0); // incoming MIDI passes through untouched
}

// A soft pluck, just enough to hear the idea without another instrument.
void DittyProcessor::renderPreview (AudioBuffer<float>& audio, float gain)
{
    const int samples = audio.getNumSamples(), channels = audio.getNumChannels();
    const float attack = 1.0f - std::exp (-1.0f / (0.003f * (float) rate)), decay = std::exp (-1.0f / (0.9f * (float) rate)), release = std::exp (-1.0f / (0.07f * (float) rate));
    auto next = generated.cbegin();
    for (int i = 0; i < samples; ++i)
    {
        for (; next != generated.cend() && (*next).samplePosition <= i; ++next)
        {
            const auto m = (*next).getMessage();
            if (m.isNoteOn())
            {
                auto* v = &voices[0];
                for (auto& c : voices) { if (! c.on && c.env < 0.0005f) { v = &c; break; } if (c.env < v->env) v = &c; }
                *v = { true, m.getNoteNumber(), 0.0, m.getMidiNoteInHertz (m.getNoteNumber()) / rate, m.getFloatVelocity(), 0.0f, 1.0f };
            }
            else for (auto& c : voices) if (c.on && c.pitch == m.getNoteNumber()) c.on = false;
        }
        float out = 0;
        for (auto& v : voices)
        {
            if (! v.on && v.env < 0.0001f) continue;
            if (v.on) { v.env += (v.target - v.env) * attack; v.target *= decay; } else v.env *= release;
            v.phase += v.inc;
            if (v.phase >= 1.0) v.phase -= 1.0;
            const float x = (float) (v.phase * MathConstants<double>::twoPi);
            out += v.env * v.level * v.level * (std::sin (x) + 0.35f * v.env * std::sin (2 * x) + 0.18f * v.env * v.env * std::sin (3 * x));
        }
        out = std::tanh (out * 0.35f) * gain;
        for (int c = 0; c < channels; ++c) audio.setSample (c, i, out);
    }
}

// ---------------------------------------------------------------- saving with the project

void DittyProcessor::getStateInformation (MemoryBlock& dest)
{
    ValueTree root ("Ditty", { { "format", 1 } });
    root.appendChild (params.copyState(), nullptr);
    {
        const ScopedLock sl (modelLock);
        String steps;
        for (int v : arp) steps << v << ' ';
        ValueTree m ("model", { { "traits", (int64) mask }, { "arp", steps }, { "arpLength", arpLen }, { "position", position }, { "melodies", melodyCount }, { "variations", variationCount } });
        for (auto& e : history)
        {
            ValueTree h ("entry");
            h.appendChild (toTree (*e.pattern, "pattern"), nullptr);
            if (e.root != e.pattern)
            {
                int index = -1;
                for (int i = 0; i < (int) history.size(); ++i) if (history[(size_t) i].pattern == e.root) index = i;
                if (index >= 0) h.setProperty ("rootIndex", index, nullptr);
                else h.appendChild (toTree (*e.root, "root"), nullptr);
            }
            m.appendChild (h, nullptr);
        }
        root.appendChild (m, nullptr);
    }
    MemoryOutputStream out (dest, false);
    GZIPCompressorOutputStream zip (out);
    root.writeToStream (zip);
}

void DittyProcessor::setStateInformation (const void* data, int size)
{
    if (data == nullptr || size <= 0) return;
    auto root = ValueTree::readFromGZIPData (data, (size_t) size);
    if (! root.hasType ("Ditty")) return;
    if (auto p = root.getChildWithName (params.state.getType()); p.isValid()) params.replaceState (p.createCopy());
    if (auto m = root.getChildWithName ("model"); m.isValid())
    {
        std::deque<Entry> loaded;
        for (auto h : m) loaded.push_back ({ fromTree (h.getChildWithName ("pattern")), nullptr });
        for (int i = 0; i < (int) loaded.size(); ++i)
        {
            auto h = m.getChild (i);
            const int r = h.getProperty ("rootIndex", -1);
            auto& e = loaded[(size_t) i];
            e.root = isPositiveAndBelow (r, (int) loaded.size()) ? loaded[(size_t) r].pattern
                   : h.getChildWithName ("root").isValid() ? fromTree (h.getChildWithName ("root")) : e.pattern;
        }
        const ScopedLock sl (modelLock);
        history = std::move (loaded);
        position = history.empty() ? -1 : jlimit (0, (int) history.size() - 1, (int) m["position"]);
        mask = (ditty::Mask) (int64) m["traits"];
        mask &= (ditty::Mask (1) << ditty::numTraits) - 1;
        auto steps = StringArray::fromTokens (m["arp"].toString(), " ", {});
        for (int i = 0; i < ditty::maxArpSteps && i < steps.size(); ++i) if (steps[i].isNotEmpty()) arp[(size_t) i] = jlimit (0, ditty::maxArpValue, steps[i].getIntValue());
        arpLen = jlimit (2, ditty::maxArpSteps, (int) m.getProperty ("arpLength", 8));
        melodyCount = m["melodies"]; variationCount = m["variations"];
    }
    publish();
}

AudioProcessorEditor* DittyProcessor::createEditor() { return new DittyEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DittyProcessor(); }
