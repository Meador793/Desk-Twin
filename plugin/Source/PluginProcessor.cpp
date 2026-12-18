#include "PluginProcessor.h"
#include "Gear.h"
#include "PluginEditor.h"

namespace
{
    void atomicMax (std::atomic<float>& a, float v) { float c = a.load(); while (v > c && ! a.compare_exchange_weak (c, v)) {} }
    void atomicAdd (std::atomic<float>& a, float v) { float c = a.load(); while (! a.compare_exchange_weak (c, c + v)) {} }
    constexpr int ticksPerSecond = 20, histLen = 3 * ticksPerSecond;

    // Energy of a sinusoid at f in x, relative scale matching sum(x^2) (Goertzel).
    double toneEnergy (const std::vector<float>& x, double f, double sr)
    {
        const double w = juce::MathConstants<double>::twoPi * f / sr, c = 2.0 * std::cos (w);
        double s1 = 0, s2 = 0;
        for (float v : x) { const double s0 = v + c * s1 - s2; s2 = s1; s1 = s0; }
        const double p = s1 * s1 + s2 * s2 - c * s1 * s2;
        return 2.0 * p / (double) x.size();
    }
}

const juce::StringArray& DeskTwin::flowNodes()
{
    static const juce::StringArray n { "Source", "Preamp", "Fader / bus", "Patch bay", "Interface" };
    return n;
}

DeskTwin::Verdict DeskTwin::judge (const Strip& s)
{
    Verdict v;
    auto set = [&v] (int lvl, int node, juce::String t, juce::String h) { if (lvl > v.level) { v.level = lvl; v.node = node; v.title = t; v.hint = h; } };
    if (! s.connected) return v;
    if (s.hiss)
        set (1, 0, "Only desk hiss, no source",
             "The path to the interface works: its noise floor arrives. Nothing is playing into it: check the source is playing, the mic cable, and 48V for a condenser.");
    else if (s.peak3 < -60.0f && s.hadSignal)
        set (2, 3, "No signal reaching the interface (it had signal earlier)",
             "Something changed since it last had signal: a cable pulled or re-patched, a mute, a fader down, or the source stopped. Check what was touched last.");
    else if (s.peak3 < -60.0f)
        set (2, 3, "No signal reaching the interface",
             "Walk the chain: source playing and cable seated, 48V if it's a condenser, preamp gain up, channel not muted and fader up, "
             "direct or bus out patched to the right interface input, and that input not muted or padded.");
    else if (s.peak3 > -0.5f)  set (2, 4, "Clipping at the converter", "Lower the preamp gain or bus trim, or the interface's input trim. The desk has more headroom than the converter.");
    else if (s.peak3 < -40.0f) set (1, 1, "Very low level", "Raise the preamp gain. Check for a pad, a mic in a line input, a bus trim turned down, or an interface input set to -10.");
    else if (s.peak3 > -6.0f)  set (1, 1, "Hot level", "Little headroom left for louder takes. Back the preamp gain off a few dB.");
    if (s.peak3 >= -60.0f && std::abs (s.dc) > 0.02f) set (1, 4, "DC offset", "Often a faulty cable or converter input, or 48V into an unbalanced line source. Swap the cable or turn 48V off.");
    if (s.peak3 >= -60.0f && s.hum > 0.5f && s.rms3 < -25.0f)
        set (1, 0, "Mains hum (" + juce::String (s.humHz) + " Hz)", "Likely a ground loop, unbalanced cable or bad shield. Try a DI ground lift, another cable or another power outlet.");
    return v;
}

// ---------- patch bay map ----------
juce::String DeskTwin::Patch::toText() const
{
    juce::String t = "p1|" + juce::String (mode) + "|" + juce::String (perRow) + "|" + juce::String (firstRow) + "|" + juce::String (firstInput);
    for (auto& [ch, e] : edits)
    {
        juce::StringArray g;
        for (auto& id : e.gear) g.add (id.removeCharacters (";~|+").substring (0, 40));
        t << ";" << ch << "~" << e.input << "~" << e.normal << "~" << e.jack.removeCharacters (";~|").substring (0, 24) << "~" << g.joinIntoString ("+");
    }
    return t;
}

DeskTwin::Patch DeskTwin::Patch::fromText (const juce::String& text)
{
    Patch p;
    const auto parts = juce::StringArray::fromTokens (text, ";", "");
    const auto head = juce::StringArray::fromTokens (parts[0], "|", "");
    if (head[0] != "p1" || head.size() < 5) return p;
    p.mode = juce::jlimit ((int) noBay, (int) notNormalled, head[1].getIntValue());
    p.perRow = juce::jlimit (1, 128, head[2].getIntValue());
    p.firstRow = juce::jlimit (1, 99, head[3].getIntValue());
    p.firstInput = juce::jlimit (1, 128, head[4].getIntValue());
    for (int i = 1; i < parts.size(); ++i)
    {
        auto f = juce::StringArray::fromTokens (parts[i], "~", "");
        const int ch = f[0].getIntValue();
        if (ch < 1 || ch > 128 || f.size() < 3) continue;
        PatchEdit e { juce::jlimit (0, 128, f[1].getIntValue()), f[3].substring (0, 24), juce::jlimit (-1, (int) notNormalled, f[2].getIntValue()) };
        e.gear = juce::StringArray::fromTokens (f[4], "+", ""); e.gear.removeEmptyStrings(); e.gear.removeRange (8, 999);
        if (! e.isEmpty()) p.edits[ch] = e;
    }
    return p;
}

DeskTwin::PatchPoint DeskTwin::patchFor (const Patch& p, int ch)
{
    PatchPoint pt;
    pt.input = juce::jlimit (1, 999, p.firstInput + ch - 1);
    pt.normal = p.mode;
    if (p.mode != noBay)
        pt.jack = "Row " + juce::String (p.firstRow + (ch - 1) / p.perRow) + ", jack " + juce::String ((ch - 1) % p.perRow + 1);
    if (auto it = p.edits.find (ch); it != p.edits.end())
    {
        if (it->second.input > 0) pt.input = it->second.input;
        if (it->second.normal >= 0) pt.normal = it->second.normal;
        if (it->second.jack.isNotEmpty()) pt.jack = it->second.jack;
        pt.gear = it->second.gear;
    }
    if (pt.normal == noBay) pt.jack = {};
    return pt;
}

juce::String DeskTwin::normalName (int n)
{
    return n == normalled ? "Normalled" : n == halfNormalled ? "Half-normalled" : n == notNormalled ? "Not normalled" : "No patch bay";
}

juce::String DeskTwin::patchAdvice (const Verdict& v, const PatchPoint& pt)
{
    if (v.level == 0) return {};
    juce::StringArray front, chain;
    for (auto& id : pt.gear) (gearIsPreamp (id) ? front : chain).add (gearName (id));
    const juce::String in = "interface input " + juce::String (pt.input);
    if (v.node < 3)
        return v.node <= 1 && front.size() > 0 ? "This channel's front end: " + front.joinIntoString (" > ") + ". Check its gain and output level too." : juce::String();

    juce::String route;
    if (chain.size() > 0)
    {
        route = "Out > " + chain.joinIntoString (" > ") + " > " + in + ".";
        if (v.title.startsWith ("No signal"))
            return route + " Check each unit is powered and not bypassed to silence, and that every patch cable in that chain is seated"
                   + (pt.normal != noBay ? " at " + pt.jack + "." : juce::String ("."));
        if (v.title.startsWith ("Clipping")) return route + " Turn down the last unit's output (" + chain[chain.size() - 1] + ") or the interface trim.";
        return route;
    }
    if (pt.normal == noBay) return "This channel is wired straight to " + in + ".";
    const juce::String where = "Patch bay " + pt.jack + " feeds " + in + " (" + normalName (pt.normal).toLowerCase() + ").";
    if (! v.title.startsWith ("No signal")) return where;
    if (pt.normal == normalled)     return where + " A cable in either jack there breaks the normal: pull it or follow it.";
    if (pt.normal == halfNormalled) return where + " A cable in the bottom jack breaks the normal (one in the top jack doesn't): pull it or follow it.";
    return where + " Not normalled, so it needs a patch cable from top to bottom: check one is in and seated.";
}

void DeskTwin::setPatch (Patch p)
{
    p.rev = juce::jmax (juce::Time::currentTimeMillis(), patch.rev + 1);
    patch = std::move (p);
    buildMixer();
}

// ---------- one copy, every channel ----------
DeskTwin::DeskTwin()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
   #ifdef DT_DESK_NAME
    desk = { DT_DESK_NAME, DT_DESK_CH, 1 }; // console edition: preset, still changeable
   #endif
    for (auto& m : meters) { m.peakHist.assign ((size_t) histLen, -120.0f); m.powHist.assign ((size_t) histLen, 0.0f); }
    startTimerHz (ticksPerSecond);
}

DeskTwin::~DeskTwin()
{
    stopTimer();
    closeInterface();
}

bool DeskTwin::isBusesLayoutSupported (const BusesLayout& l) const
{
    // Any width the host offers: a stereo track works, a wide track (REAPER, Pro Tools) carries more inputs.
    const auto in = l.getMainInputChannelSet();
    return in == l.getMainOutputChannelSet() && in.size() >= 1 && in.size() <= maxInputs;
}

void DeskTwin::capture (const float* const* data, int chans, int n, double rate)
{
    chans = juce::jmin (chans, maxInputs);
    for (int c = 0; c < chans; ++c)
    {
        const float* d = data[c];
        if (d == nullptr) continue;
        float p = 0.0f, sq = 0.0f, sm = 0.0f;
        for (int i = 0; i < n; ++i) { p = juce::jmax (p, std::abs (d[i])); sq += d[i] * d[i]; sm += d[i]; }
        atomicMax (peak[(size_t) c], p); atomicAdd (sumSq[(size_t) c], sq); atomicAdd (sum[(size_t) c], sm);
    }
    samples += n;
    numInputs = chans;
    captureRate = rate;
    lastAudio = juce::Time::getMillisecondCounter();

    // Copy for the hum check; dropped if the message thread falls behind.
    const auto w = fifo.write (n);
    for (int c = 0; c < chans; ++c)
        if (data[c] != nullptr)
        {
            if (w.blockSize1 > 0) fifoBuf.copyFrom (c, w.startIndex1, data[c], w.blockSize1);
            if (w.blockSize2 > 0) fifoBuf.copyFrom (c, w.startIndex2, data[c] + w.blockSize1, w.blockSize2);
        }
}

void DeskTwin::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (source.load() == trackSource)
        capture (buffer.getArrayOfReadPointers(), buffer.getNumChannels(), buffer.getNumSamples(), getSampleRate());
    // Audio passes through untouched.
}

void DeskTwin::audioDeviceIOCallbackWithContext (const float* const* in, int numIn, float* const* out, int numOut, int n,
                                                 const juce::AudioIODeviceCallbackContext&)
{
    for (int c = 0; c < numOut; ++c) if (out[c] != nullptr) juce::FloatVectorOperations::clear (out[c], n);
    if (source.load() == interfaceSource) capture (in, numIn, n, captureRate.load());
}

void DeskTwin::audioDeviceAboutToStart (juce::AudioIODevice* d)
{
    captureRate = d->getCurrentSampleRate();
}

void DeskTwin::openInterface()
{
    // Open the interface's inputs only, at the DAW's own sample rate so the DAW's settings never change.
    deviceOpen = true;
    juce::AudioDeviceManager::AudioDeviceSetup want;
    want.sampleRate = hostRate;
    want.useDefaultInputChannels = false;
    want.inputChannels.setRange (0, maxInputs, true);
    want.useDefaultOutputChannels = false;
    deviceError = devices.initialise (maxInputs, 0, savedDevice.get(), true, {}, &want);
    if (savedDevice == nullptr && deviceError.isEmpty())
    {
        // First run: pick the input device with the most inputs (the console's interface, not a built-in mic).
        if (auto* type = devices.getCurrentDeviceTypeObject())
        {
            juce::String best; int most = 0;
            for (auto& name : type->getDeviceNames (true))
                if (std::unique_ptr<juce::AudioIODevice> d { type->createDevice ({}, name) }; d != nullptr && d->getInputChannelNames().size() > most)
                    { most = d->getInputChannelNames().size(); best = name; }
            auto setup = devices.getAudioDeviceSetup();
            if (best.isNotEmpty() && best != setup.inputDeviceName)
            {
                setup.inputDeviceName = best; setup.outputDeviceName = {};
                setup.useDefaultInputChannels = false; setup.inputChannels.setRange (0, maxInputs, true);
                deviceError = devices.setAudioDeviceSetup (setup, true);
            }
        }
    }
    devices.addAudioCallback (this);
}

void DeskTwin::closeInterface()
{
    if (! deviceOpen) return;
    devices.removeAudioCallback (this);
    devices.closeAudioDevice();
    deviceOpen = false;
}

void DeskTwin::setSource (int s)
{
    s = s == trackSource ? trackSource : interfaceSource;
    if (s == source.load()) return;
    source = s;
    numInputs = 0;
    if (s == trackSource) closeInterface();
    for (auto& m : meters) m.seen = false;
    chHeard.fill (false);
}

juce::String DeskTwin::getInputStatus() const
{
    if (source.load() == trackSource)
        return receiving() ? "Reading " + juce::String (numInputs.load()) + " channels from this track."
                           : "Waiting for audio on this track. Press play or record-arm it.";
    if (deviceError.isNotEmpty())
        return "Can't open the interface: " + deviceError + " Pick another device or driver type below, or use the multichannel track.";
    auto* d = const_cast<juce::AudioDeviceManager&> (devices).getCurrentAudioDevice();
    if (d == nullptr) return "Opening the audio interface...";
    const auto name = d->getName() + ", " + juce::String (d->getActiveInputChannels().countNumberOfSetBits()) + " inputs at " + juce::String (d->getCurrentSampleRate() / 1000.0, 1) + " kHz";
    return receiving() ? "Listening to " + name + "."
                       : name + ": no audio yet. If your DAW has the interface to itself (Pro Tools often does), use the multichannel track instead.";
}

bool DeskTwin::receiving() const { return juce::Time::getMillisecondCounter() - lastAudio.load() < 1000; }

juce::String DeskTwin::getChannelName (int ch) const { const auto it = names.find (ch); return it != names.end() ? it->second : juce::String(); }

void DeskTwin::setChannelName (int ch, const juce::String& n)
{
    if (ch < 1 || ch > maxInputs) return;
    const auto t = n.trim().substring (0, 40);
    if (t.isEmpty()) names.erase (ch); else names[ch] = t;
    buildMixer();
}

void DeskTwin::setDesk (const juce::String& name, int channels)
{
    desk = { name, juce::jlimit (1, maxInputs, channels), juce::Time::currentTimeMillis() };
    chHeard.fill (false);
    buildMixer();
}

void DeskTwin::measure()
{
    const int n = samples.exchange (0), chans = numInputs.load();
    const bool fresh = n > 0;
    for (int c = 0; c < maxInputs; ++c)
    {
        auto& m = meters[(size_t) c];
        const float p = peak[(size_t) c].exchange (0.0f), sq = sumSq[(size_t) c].exchange (0.0f), sm = sum[(size_t) c].exchange (0.0f);
        if (c >= chans) { m = Meter { m.peakHist, m.powHist }; std::fill (m.peakHist.begin(), m.peakHist.end(), -120.0f); std::fill (m.powHist.begin(), m.powHist.end(), 0.0f); continue; }
        m.peak = toDb (p);
        std::rotate (m.peakHist.begin(), m.peakHist.begin() + 1, m.peakHist.end()); m.peakHist.back() = m.peak;
        std::rotate (m.powHist.begin(), m.powHist.begin() + 1, m.powHist.end()); m.powHist.back() = fresh ? sq / (float) n : 0.0f;
        if (fresh) m.dc = 0.9f * m.dc + 0.1f * (sm / (float) n);
        if (m.peak > -60.0f) m.seen = true;                       // channel in use from now on
        if (m.peak > -0.5f) m.clipAt = juce::Time::getMillisecondCounter();
    }

    // Pull audio for the hum check and analyse it twice a second.
    const auto r = fifo.read (fifo.getNumReady());
    auto take = [&] (int start, int size)
    {
        for (int i = 0; i < size; ++i)
        {
            for (int c = 0; c < chans; ++c) humBuf.setSample (c, humPos, fifoBuf.getSample (c, start + i));
            humPos = (humPos + 1) % humBuf.getNumSamples();
            humFill = juce::jmin (humFill + 1, humBuf.getNumSamples());
        }
    };
    take (r.startIndex1, r.blockSize1); take (r.startIndex2, r.blockSize2);
    if (++humTick >= ticksPerSecond / 2 && humFill == humBuf.getNumSamples())
    {
        humTick = 0;
        std::vector<float> x ((size_t) humBuf.getNumSamples());
        const double rate = captureRate.load() > 0 ? captureRate.load() : 48000.0;
        for (int c = 0; c < chans; ++c)
        {
            auto& m = meters[(size_t) c];
            if (m.peak < -90.0f) { m.hum = 0.0f; continue; }
            std::copy (humBuf.getReadPointer (c), humBuf.getReadPointer (c) + x.size(), x.begin());
            double total = 0; for (float v : x) total += (double) v * v;
            if (total < 1e-9) { m.hum = 0.0f; continue; }
            const double e50 = toneEnergy (x, 50, rate) + toneEnergy (x, 100, rate) + toneEnergy (x, 150, rate);
            const double e60 = toneEnergy (x, 60, rate) + toneEnergy (x, 120, rate) + toneEnergy (x, 180, rate);
            m.hum = (float) juce::jlimit (0.0, 1.0, juce::jmax (e50, e60) / total);
            m.humHz = e60 >= e50 ? 60 : 50;
        }
    }
}

void DeskTwin::buildMixer()
{
    const int n = desk.isSet() ? desk.ch : 0, chans = numInputs.load();
    const auto now = nowMs();
    // An input reached by another channel's patch cable can't tell us about the channel normalled to it.
    std::map<int, int> cabledTo;   // input -> channel patched into it by hand
    for (auto& [ch, e] : patch.edits) if (e.input > 0 && ch <= n) cabledTo[e.input] = ch;
    mixer.assign ((size_t) n, Strip());
    for (int ch = 1; ch <= n; ++ch)
    {
        auto& s = mixer[(size_t) ch - 1];
        s.ch = ch;
        s.input = patchFor (patch, ch).input;
        s.name = getChannelName (ch);
        s.connected = s.input >= 1 && s.input <= chans;
        const auto it = cabledTo.find (s.input);
        const bool own = it == cabledTo.end() || it->second == ch;
        if (s.connected)
        {
            const auto& m = meters[(size_t) s.input - 1];
            s.peak = m.peak;
            s.peak3 = *std::max_element (m.peakHist.begin(), m.peakHist.end());
            float meanPow = 0.0f; for (float v : m.powHist) meanPow += v;
            s.rms3 = toDb (std::sqrt (meanPow / (float) m.powHist.size()));
            s.dc = m.dc; s.hum = m.hum; s.humHz = m.humHz;
            s.clip = juce::Time::getMillisecondCounter() - m.clipAt < 1500;
            if (own && s.peak3 > -60.0f)
            {
                if (! chHeard[(size_t) ch]) chFirstAt[(size_t) ch] = now;
                chHeard[(size_t) ch] = true; chLastAt[(size_t) ch] = now;
            }
            // Desk hiss: a live channel path leaves a noise floor well above a converter's idle input,
            // even with nothing playing. shortcut: fixed -96..-60 dBFS window, tune per interface if needed.
            s.hiss = own && s.peak3 <= -60.0f && s.rms3 > -96.0f;
        }
        s.hadSignal = chHeard[(size_t) ch];
        const auto e = patch.edits.find (ch);
        const bool setUp = e != patch.edits.end() && (e->second.input > 0 || e->second.jack.isNotEmpty() || ! e->second.gear.isEmpty());
        s.inUse = s.hadSignal || s.hiss || setUp || s.name.isNotEmpty();
    }
}

float DeskTwin::inputPeak3 (int input) const
{
    if (input < 1 || input > juce::jmin (numInputs.load(), maxInputs)) return -120.0f;
    const auto& h = meters[(size_t) input - 1].peakHist;
    return *std::max_element (h.begin(), h.end());
}

std::vector<DeskTwin::Issue> DeskTwin::checkSetup() const
{
    std::vector<Issue> out;
    const int inputs = numInputs.load();
    if (! desk.isSet()) return out;
    auto chName = [this] (int ch) { const auto n = getChannelName (ch); return "Ch " + juce::String (ch) + (n.isNotEmpty() ? " " + n : juce::String()); };

    std::map<int, std::vector<int>> byInput;          // interface input -> console channels patched to it
    for (int ch = 1; ch <= desk.ch; ++ch) byInput[patchFor (patch, ch).input].push_back (ch);
    auto freeInput = [&] (int notThis)
    {
        for (int in = 1; in <= juce::jmax (inputs, desk.ch); ++in)
            if (in != notThis && byInput.count (in) == 0 && (inputs == 0 || in <= inputs)) return in;
        return 0;
    };

    // 1. Two channels into one input. A patch cable takes over a normalled input, so that's only a problem
    //    when two cables go into one jack, there's no bay to re-patch with, or the channel losing its normal is in use.
    auto inUse = [this] (int ch) { return ch >= 1 && ch <= (int) mixer.size() && mixer[(size_t) ch - 1].inUse; };
    for (auto& [in, chans] : byInput)
    {
        if (chans.size() < 2) continue;
        std::vector<int> cabled, normal;
        for (int c : chans) { const auto e = patch.edits.find (c); (e != patch.edits.end() && e->second.input > 0 ? cabled : normal).push_back (c); }
        juce::StringArray names; for (int c : chans) names.add (chName (c));
        const int f = freeInput (in);
        const juce::String freeText = f > 0 ? " to input " + juce::String (f) + " (free)" : juce::String (" to another input");
        Issue i; i.inputs = { in }; i.channels = chans;
        if (cabled.size() >= 2 || patch.mode == noBay)
        {
            i.level = 2;
            i.title = names.joinIntoString (" and ") + " are all patched to interface input " + juce::String (in) + ".";
            i.fix = "An input takes one cable. Re-patch " + chName (chans.back()) + freeText + " on the PATCH BAY page, or drag its cable on the bay.";
        }
        else
        {
            std::vector<int> lost;
            for (int c : normal) if (inUse (c)) lost.push_back (c);
            if (lost.empty()) continue;   // the channel that lost its normal isn't used: fine
            i.level = 1; i.channels = lost;
            i.title = "Patching " + chName (cabled.front()) + " into input " + juce::String (in) + " breaks " + chName (lost.front()) + "'s normal, so it no longer reaches the interface.";
            i.fix = "If you need both, patch " + chName (lost.front()) + freeText + ".";
        }
        out.push_back (i);
    }

    if (inputs > 0)
    {
        // 2. A channel you use (named, or re-patched by hand) sent past the interface's last input.
        for (int ch = 1; ch <= desk.ch; ++ch)
        {
            const int in = patchFor (patch, ch).input;
            const auto e = patch.edits.find (ch);
            if (in <= inputs || (getChannelName (ch).isEmpty() && (e == patch.edits.end() || e->second.input <= 0))) continue;
            Issue i; i.level = 2; i.channels = { ch };
            i.title = chName (ch) + " is patched to input " + juce::String (in) + ", but the interface has " + juce::String (inputs) + " inputs.";
            const int f = freeInput (0);
            i.fix = f > 0 ? "Patch it to input " + juce::String (f) + " (free) on the PATCH BAY page, or drag its cable on the bay." : juce::String ("Free an input first, then re-patch it.");
            out.push_back (i);
        }
        // 3. A bigger console than interface: say which channels can't be recorded at once.
        if (desk.ch > inputs)
        {
            Issue i; i.level = 0;
            i.title = "Your " + desk.name + " has " + juce::String (desk.ch) + " channels and the interface " + juce::String (inputs) + " inputs.";
            i.fix = "Only " + juce::String (inputs) + " channels can go to the DAW at once. Use the patch bay to choose which ones feed inputs 1-" + juce::String (inputs) + ".";
            out.push_back (i);
        }

        // 4. Signal on an input no channel uses, while a channel in use is silent: probably a cable in the wrong jack.
        // Orphan input: has signal, but no named channel is patched to it.
        std::vector<int> orphans, silent;
        for (int in = 1; in <= inputs; ++in)
        {
            if (inputPeak3 (in) <= -50.0f) continue;
            bool accounted = false;
            if (auto it = byInput.find (in); it != byInput.end())
                for (int c : it->second)   // a channel cabled here, named, or set up by you accounts for the signal
                {
                    const auto e = patch.edits.find (c);
                    accounted |= getChannelName (c).isNotEmpty() || (e != patch.edits.end() && ! e->second.isEmpty());
                }
            if (accounted) continue;
            // Whether it is a wrong jack is decided below, by timing.
            const int layoutCh = in - patch.firstInput + 1;   // a half-normal still splits its channel here: expected
            if (layoutCh >= 1 && layoutCh <= desk.ch && byInput.count (in) == 0 && patchFor (patch, layoutCh).normal == halfNormalled) continue;
            orphans.push_back (in);
        }
        // Silent channels in use (hiss means their own path works, so they aren't the wrong-jack case).
        for (auto& st : mixer) if (st.connected && st.inUse && ! st.hiss && st.peak3 < -60.0f) silent.push_back (st.ch);
        for (int in : orphans)
        {
            Issue i; i.inputs = { in };
            // When the input's own channel came alive (0 = no channel of ours heard there).
            juce::uint32 startAt = 0;
            if (auto it = byInput.find (in); it != byInput.end())
                for (int c : it->second) if (chHeard[(size_t) c]) startAt = startAt == 0 ? chFirstAt[(size_t) c] : juce::jmin (startAt, chFirstAt[(size_t) c]);
            // A wrong jack looks like: one channel goes quiet as another input comes alive (within 20 s),
            // or a channel set up but never heard while signal sits on an unused input.
            std::vector<int> fits;
            for (int c : silent)
            {
                const auto last = chHeard[(size_t) c] ? chLastAt[(size_t) c] : 0u;
                const bool together = last != 0 && startAt != 0 && (last > startAt ? last - startAt : startAt - last) < 20000;
                const bool neverHeard = last == 0 && startAt == 0;   // set up, never heard; input alive with no channel of ours
                if (together || neverHeard || (last == 0 && startAt != 0 && getChannelName (c).isNotEmpty())) fits.push_back (c);
            }
            if (! fits.empty())
            {
                // Pair with the fitting silent channel whose input is nearest: the likeliest wrong jack.
                auto key = [&] (int c) { return std::make_pair (std::abs (patchFor (patch, c).input - in), getChannelName (c).isEmpty()); };
                auto best = std::min_element (fits.begin(), fits.end(), [&] (int a, int b) { return key (a) < key (b); });   // ties: named first
                const int ch = *best; silent.erase (std::find (silent.begin(), silent.end(), ch));
                i.level = 2; i.channels = { ch };
                i.title = chHeard[(size_t) ch] && startAt != 0
                    ? chName (ch) + " went quiet just as input " + juce::String (in) + " came alive."
                    : chName (ch) + " is silent, but input " + juce::String (in) + " has signal from a channel you aren't using.";
                i.fix = "Likely a cable in the wrong jack: move it to input " + juce::String (patchFor (patch, ch).input) + ", or if " + chName (ch)
                        + " really goes to input " + juce::String (in) + ", drag its cable to " + juce::String (in) + " on the bay.";
            }
            else if (byInput.count (in) == 0)
            {
                i.level = 1;
                i.title = "Input " + juce::String (in) + " has signal but isn't mapped to a console channel.";
                i.fix = "Set which channel feeds it on the PATCH BAY page so it's checked too.";
            }
            else continue;   // an unnamed channel getting signal: just a source added mid-session
            out.push_back (i);
        }
    }

    // 5. One physical unit on two channels at once.
    std::map<juce::String, std::vector<int>> gearUse;
    for (int ch = 1; ch <= desk.ch; ++ch) for (auto& id : patchFor (patch, ch).gear) if (! id.startsWith ("custom:")) gearUse[id].push_back (ch);
    for (auto& [id, chans] : gearUse)
        if (chans.size() > 1)
        {
            Issue i; i.level = 1; i.channels = chans;
            juce::StringArray names; for (int c : chans) names.add (chName (c));
            i.title = juce::String (gearName (id)) + " is on " + names.joinIntoString (" and ") + ".";
            i.fix = "If you have one " + juce::String (gearName (id)) + ", it can only be in one channel's chain. Remove it from the others, or ignore this if you own " + juce::String ((int) chans.size()) + ".";
            out.push_back (i);
        }

    std::stable_sort (out.begin(), out.end(), [] (const Issue& a, const Issue& b) { return a.level > b.level; });
    return out;
}

void DeskTwin::timerCallback()
{
    if (source.load() == interfaceSource && ! deviceOpen && hostRate > 0.0) openInterface();
    measure();
    buildMixer();
}

void DeskTwin::getStateInformation (juce::MemoryBlock& dest)
{
    juce::ValueTree t ("DeskTwin");
    t.setProperty ("source", source.load(), nullptr);
    t.setProperty ("deskName", desk.name, nullptr);
    t.setProperty ("deskCh", desk.ch, nullptr);
    t.setProperty ("patch", patch.toText(), nullptr);
    juce::StringArray nm;
    for (auto& [ch, n] : names) nm.add (juce::String (ch) + "=" + n.removeCharacters ("\n"));
    t.setProperty ("names", nm.joinIntoString ("\n"), nullptr);
    t.setProperty ("uiW", uiWidth, nullptr);
    t.setProperty ("uiH", uiHeight, nullptr);
    auto xml = t.createXml();
    if (auto dev = devices.createStateXml()) xml->addChildElement (dev.release());
    else if (savedDevice != nullptr) xml->addChildElement (new juce::XmlElement (*savedDevice));
    copyXmlToBinary (*xml, dest);
}

void DeskTwin::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr) return;
    if (auto* dev = xml->getChildByName ("DEVICESETUP")) savedDevice = std::make_unique<juce::XmlElement> (*dev);
    const auto t = juce::ValueTree::fromXml (*xml);
    setSource ((int) t.getProperty ("source", (int) interfaceSource));
    if ((int) t.getProperty ("deskCh", 0) > 0) desk = { t.getProperty ("deskName", "").toString(), (int) t.getProperty ("deskCh"), 1 };
    if (t.hasProperty ("patch")) patch = Patch::fromText (t.getProperty ("patch").toString());
    uiWidth = juce::jlimit (900, 2400, (int) t.getProperty ("uiW", uiWidth));
    uiHeight = juce::jlimit (500, 1400, (int) t.getProperty ("uiH", uiHeight));
    names.clear();
    for (auto& line : juce::StringArray::fromLines (t.getProperty ("names", "").toString()))
        if (const int ch = line.upToFirstOccurrenceOf ("=", false, false).getIntValue(); ch >= 1 && ch <= maxInputs)
            names[ch] = line.fromFirstOccurrenceOf ("=", false, false).substring (0, 40);
    if (deviceOpen) { closeInterface(); }   // reopen with the saved device on the next tick
    buildMixer();
}

juce::AudioProcessorEditor* DeskTwin::createEditor() { return new DeskTwinEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DeskTwin(); }
