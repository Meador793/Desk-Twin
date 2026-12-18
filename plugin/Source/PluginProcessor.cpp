#include "PluginProcessor.h"
#include "PluginEditor.h"
#if JUCE_MAC || JUCE_LINUX
 #include <sys/socket.h>
#endif

namespace
{
    void atomicMax (std::atomic<float>& a, float v) { float c = a.load(); while (v > c && ! a.compare_exchange_weak (c, v)) {} }
    void atomicAdd (std::atomic<float>& a, float v) { float c = a.load(); while (! a.compare_exchange_weak (c, c + v)) {} }
    constexpr int ticksPerSecond = 20, histLen = 3 * ticksPerSecond;
    constexpr juce::uint32 peerTimeoutMs = 3000, hubLostMs = 1500;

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
    static const juce::StringArray n { "Source", "Preamp", "Fader / bus", "Interface", "DAW track" };
    return n;
}

DeskTwin::Verdict DeskTwin::judge (const Strip& s)
{
    Verdict v;
    auto set = [&v] (int lvl, int node, juce::String t, juce::String h) { if (lvl > v.level) { v.level = lvl; v.node = node; v.title = t; v.hint = h; } };
    if (s.peak3 < -60.0f)
        set (2, 3, "No signal reaching this track",
             "Walk the chain: source playing and cable seated, 48V if it's a condenser, preamp gain up, channel not muted and fader up, "
             "bus or direct out patched to the right interface input, that input not muted or padded, and this track's input set to it "
             "(record-armed or input monitoring on).");
    else if (s.peak3 > -0.5f)  set (2, 3, "Clipping at the converter", "Lower the preamp gain or bus trim, or the interface's input trim. The desk has more headroom than the converter.");
    else if (s.peak3 < -40.0f) set (1, 1, "Very low level", "Raise the preamp gain. Check for a pad, a mic in a line input, a bus trim turned down, or an interface input set to -10.");
    else if (s.peak3 > -6.0f)  set (1, 1, "Hot level", "Little headroom left for louder takes. Back the preamp gain off a few dB.");
    if (s.peak3 >= -60.0f && std::abs (s.dc) > 0.02f) set (1, 3, "DC offset", "Often a faulty cable or converter input, or 48V into an unbalanced line source. Swap the cable or turn 48V off.");
    if (s.peak3 >= -60.0f && s.hum > 0.5f && s.rms3 < -25.0f)
        set (1, 0, "Mains hum (" + juce::String (s.humHz) + " Hz)", "Likely a ground loop, unbalanced cable or bad shield. Try a DI ground lift, another cable or another power outlet.");
    return v;
}

// ---------- patch bay map ----------
juce::String DeskTwin::Patch::toText() const
{
    juce::String t = "p1|" + juce::String (mode) + "|" + juce::String (perRow) + "|" + juce::String (firstRow) + "|" + juce::String (firstInput);
    for (auto& [ch, e] : edits)
        t << ";" << ch << "~" << e.input << "~" << e.normal << "~" << e.jack.removeCharacters (";~|").substring (0, 24);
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
        if (e.input > 0 || e.jack.isNotEmpty() || e.normal >= 0) p.edits[ch] = e;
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
    if (v.level == 0 || v.node != 3) return {};
    const juce::String in = "interface input " + juce::String (pt.input);
    if (pt.normal == noBay) return "This channel goes straight to " + in + ": set this track's input to it.";
    const juce::String where = "Patch bay " + pt.jack + " feeds " + in + " (" + normalName (pt.normal).toLowerCase() + ").";
    if (! v.title.startsWith ("No signal")) return where;
    if (pt.normal == normalled)     return where + " A cable in either jack there breaks the normal: pull it or follow it. Then check the track's input is " + in + ".";
    if (pt.normal == halfNormalled) return where + " A cable in the bottom jack breaks the normal (one in the top jack doesn't): pull it or follow it. Then check the track's input is " + in + ".";
    return where + " Not normalled, so it needs a patch cable from top to bottom: check one is in and seated. Then check the track's input is " + in + ".";
}

void DeskTwin::setPatch (Patch p)
{
    p.rev = juce::jmax (juce::Time::currentTimeMillis(), patch.rev + 1);
    patch = std::move (p);
}

void DeskTwin::adoptPatch (const juce::var& rev, const juce::var& text)
{
    if (text.isString() && (juce::int64) rev > patch.rev) { patch = Patch::fromText (text.toString()); patch.rev = (juce::int64) rev; }
}

DeskTwin::DeskTwin()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    addParameter (deskChannel = new juce::AudioParameterInt ({ "deskChannel", 1 }, "Desk channel", 0, 128, 0,
                      juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return v == 0 ? juce::String ("Auto") : juce::String (v); })));
   #ifdef DT_DESK_NAME
    desk = { DT_DESK_NAME, DT_DESK_CH, 1 }; // console edition: preset, still changeable
   #endif
    client.bindToPort (0, "127.0.0.1");
    tryBecomeHub();
    startTimerHz (ticksPerSecond);
}

DeskTwin::~DeskTwin()
{
    stopTimer();
    if (! isHub())
    {
        const auto bye = makeReport (id, {}, 0, {}, desk, true);
        client.write ("127.0.0.1", port, bye.toRawUTF8(), (int) bye.getNumBytesAsUTF8());
    }
}

bool DeskTwin::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet();
    return in == l.getMainOutputChannelSet() && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void DeskTwin::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(), chs = buffer.getNumChannels();
    float p = 0.0f, sq = 0.0f, sm = 0.0f;
    for (int c = 0; c < chs; ++c)
    {
        const float* d = buffer.getReadPointer (c);
        for (int i = 0; i < n; ++i) { p = juce::jmax (p, std::abs (d[i])); sq += d[i] * d[i]; sm += d[i]; }
    }
    atomicMax (peak, p); atomicAdd (sumSq, sq); atomicAdd (sum, sm);
    samples += n * juce::jmax (1, chs);

    // Mono copy for the hum check; dropped if the message thread falls behind.
    if (chs > 0)
    {
        const auto w = fifo.write (n);
        auto put = [&] (int start, int size, int offset)
        {
            for (int i = 0; i < size; ++i)
            {
                float v = 0.0f;
                for (int c = 0; c < chs; ++c) v += buffer.getSample (c, offset + i);
                fifoBuf[(size_t) (start + i)] = v / (float) chs;
            }
        };
        put (w.startIndex1, w.blockSize1, 0);
        put (w.startIndex2, w.blockSize2, w.blockSize1);
    }
    // Audio passes through untouched.
}

void DeskTwin::updateTrackProperties (const TrackProperties& p)
{
    // Some hosts (e.g. Ableton Live) send partial updates, so only replace what was sent.
    const juce::ScopedLock sl (nameLock);
    if (p.name.has_value() && p.name->isNotEmpty()) trackName = *p.name;
}

juce::String DeskTwin::getTrackName() const { const juce::ScopedLock sl (nameLock); return trackName.isNotEmpty() ? trackName : manualName; }
bool DeskTwin::hostSendsName() const { const juce::ScopedLock sl (nameLock); return trackName.isNotEmpty(); }
juce::String DeskTwin::getManualName() const { const juce::ScopedLock sl (nameLock); return manualName; }
void DeskTwin::setManualName (const juce::String& n) { const juce::ScopedLock sl (nameLock); manualName = n.substring (0, 40); }

void DeskTwin::setDesk (const juce::String& name, int channels)
{
    desk = { name, juce::jlimit (1, 128, channels), juce::Time::currentTimeMillis() };
}

void DeskTwin::adoptDesk (const juce::var& d)
{
    const auto rev = (juce::int64) d["rev"];
    if (rev > desk.rev && (int) d["ch"] > 0) desk = { d["name"].toString(), juce::jlimit (1, 128, (int) d["ch"]), rev };
}

juce::String DeskTwin::makeReport (const juce::String& id, const juce::String& name, int wantCh, const Strip& s, const Desk& d, bool bye,
                                   const Patch* patch, bool withPatch)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("v", 2);
    o->setProperty ("id", id);
    if (bye) { o->setProperty ("bye", true); return juce::JSON::toString (juce::var (o), true); }
    auto r1 = [] (float x) { return std::round (x * 10.0f) / 10.0f; };
    o->setProperty ("name", name);
    o->setProperty ("ch", wantCh);
    o->setProperty ("peak", r1 (s.peak));
    o->setProperty ("peak3", r1 (s.peak3));
    o->setProperty ("rms3", r1 (s.rms3));
    o->setProperty ("dc", std::round (s.dc * 1000.0f) / 1000.0f);
    o->setProperty ("hum", std::round (s.hum * 100.0f) / 100.0f);
    o->setProperty ("humHz", s.humHz);
    auto* dk = new juce::DynamicObject();
    dk->setProperty ("name", d.name); dk->setProperty ("ch", d.ch); dk->setProperty ("rev", d.rev);
    o->setProperty ("desk", juce::var (dk));
    if (patch != nullptr)
    {
        o->setProperty ("prev", patch->rev);
        if (withPatch) o->setProperty ("patch", patch->toText()); // only when the hub has an older map
    }
    return juce::JSON::toString (juce::var (o), true);
}

void DeskTwin::measure()
{
    const float p = peak.exchange (0.0f), sq = sumSq.exchange (0.0f), sm = sum.exchange (0.0f);
    const int n = samples.exchange (0);
    lastPeakDb = toDb (p);
    const float pow = n > 0 ? sq / (float) n : 0.0f;

    peakHist.push_back (lastPeakDb); powHist.push_back (pow);
    if ((int) peakHist.size() > histLen) { peakHist.erase (peakHist.begin()); powHist.erase (powHist.begin()); }

    mine.peak = lastPeakDb;
    mine.peak3 = *std::max_element (peakHist.begin(), peakHist.end());
    float meanPow = 0.0f; for (float v : powHist) meanPow += v;
    mine.rms3 = toDb (std::sqrt (meanPow / (float) powHist.size()));
    if (n > 0) mine.dc = 0.9f * mine.dc + 0.1f * (sm / (float) n);

    // Pull audio for the hum check and analyse it twice a second.
    const auto r = fifo.read (fifo.getNumReady());
    auto take = [this] (int start, int size) { for (int i = 0; i < size; ++i) { humBuf[(size_t) humPos] = fifoBuf[(size_t) (start + i)]; humPos = (humPos + 1) % (int) humBuf.size(); humFill = juce::jmin (humFill + 1, (int) humBuf.size()); } };
    take (r.startIndex1, r.blockSize1); take (r.startIndex2, r.blockSize2);
    if (++humTick >= ticksPerSecond / 2 && humFill == (int) humBuf.size())
    {
        humTick = 0;
        double total = 0; for (float v : humBuf) total += (double) v * v;
        if (total > 1e-9)
        {
            const double e50 = toneEnergy (humBuf, 50, sampleRate) + toneEnergy (humBuf, 100, sampleRate) + toneEnergy (humBuf, 150, sampleRate);
            const double e60 = toneEnergy (humBuf, 60, sampleRate) + toneEnergy (humBuf, 120, sampleRate) + toneEnergy (humBuf, 180, sampleRate);
            mine.hum = (float) juce::jlimit (0.0, 1.0, juce::jmax (e50, e60) / total);
            mine.humHz = e60 >= e50 ? 60 : 50;
        }
        else mine.hum = 0.0f;
    }
}

void DeskTwin::tryBecomeHub()
{
    lastHubTry = juce::Time::getMillisecondCounter();
    auto s = std::make_unique<juce::DatagramSocket> (false);
    // JUCE makes datagram sockets reusable; the hub port must be exclusive so only one copy wins.
    s->setEnablePortReuse (false);
   #if JUCE_MAC || JUCE_LINUX
    int off = 0;
    setsockopt (s->getRawSocketHandle(), SOL_SOCKET, SO_REUSEADDR, &off, sizeof (off));
   #endif
    if (s->bindToPort (port, "127.0.0.1")) { hubSocket = std::move (s); peers.clear(); }
}

void DeskTwin::hubAssign (Peer& pr, const juce::String& peerId)
{
    auto taken = [&] (int ch) { for (auto& [k, o] : peers) if (k != peerId && o.ch == ch) return true; return false; };
    if (pr.wantCh > 0) { pr.ch = pr.wantCh; return; }
    if (pr.ch > 0 && ! taken (pr.ch)) return;
    for (int c = 1; c <= 128; ++c) if (! taken (c)) { pr.ch = c; return; }
    pr.ch = 0;
}

void DeskTwin::hubIngest (const juce::String& peerId, const juce::var& m)
{
    auto& pr = peers[peerId];
    pr.name = m["name"].toString().substring (0, 40);
    pr.wantCh = juce::jlimit (0, 128, (int) m["ch"]);
    pr.s.peak = (float) (double) m["peak"]; pr.s.peak3 = (float) (double) m["peak3"]; pr.s.rms3 = (float) (double) m["rms3"];
    pr.s.dc = (float) (double) m["dc"]; pr.s.hum = (float) (double) m["hum"]; pr.s.humHz = (int) m["humHz"];
    pr.seen = juce::Time::getMillisecondCounter();
    if (pr.s.peak > -0.5f) pr.clipAt = pr.seen;
    hubAssign (pr, peerId);
    adoptDesk (m["desk"]);
    adoptPatch (m["prev"], m["patch"]);
    pr.patchRev = juce::jmax ((juce::int64) m["prev"], pr.patchRev);
}

void DeskTwin::hubBuildMixer()
{
    const auto now = juce::Time::getMillisecondCounter();
    for (auto it = peers.begin(); it != peers.end();)
        it = now - it->second.seen > peerTimeoutMs ? peers.erase (it) : std::next (it);
    mixer.clear();
    for (auto& [k, pr] : peers)
    {
        Strip s = pr.s; s.ch = pr.ch; s.id = k; s.name = pr.name; s.clip = now - pr.clipAt < 1500; s.mine = k == id;
        if (s.ch > 0) mixer.push_back (s);
    }
    std::sort (mixer.begin(), mixer.end(), [] (const Strip& a, const Strip& b) { return a.ch < b.ch; });
}

juce::String DeskTwin::mixerJson (juce::int64 peerPatchRev) const
{
    juce::Array<juce::var> m;
    for (auto& s : mixer)
        m.add (juce::Array<juce::var> { s.ch, s.name, s.peak, s.clip ? 1 : 0, s.id, s.peak3, s.rms3, s.dc, s.hum, s.humHz });
    auto* o = new juce::DynamicObject();
    o->setProperty ("m", m);
    auto* dk = new juce::DynamicObject();
    dk->setProperty ("name", desk.name); dk->setProperty ("ch", desk.ch); dk->setProperty ("rev", desk.rev);
    o->setProperty ("desk", juce::var (dk));
    o->setProperty ("prev", patch.rev);
    if (peerPatchRev < patch.rev) o->setProperty ("patch", patch.toText()); // that copy has an older map
    return juce::JSON::toString (juce::var (o), true);
}

void DeskTwin::timerCallback()
{
    measure();
    const auto now = juce::Time::getMillisecondCounter();
    const auto report = makeReport (id, getTrackName(), deskChannel->get(), mine, desk, false, &patch, ! isHub() && patch.rev > hubPatchRev);

    if (isHub())
    {
        hubIngest (id, juce::JSON::parse (report));
        static thread_local char buf[16384];
        juce::String ip; int fromPort = 0;
        while (hubSocket->waitUntilReady (true, 0) == 1)
        {
            const int n = hubSocket->read (buf, (int) sizeof (buf), false, ip, fromPort);
            if (n <= 0) break;
            const auto msg = juce::JSON::parse (juce::String::fromUTF8 (buf, n));
            const auto pid = msg["id"].toString();
            if (pid.isEmpty()) continue;
            if ((bool) msg["bye"]) { peers.erase (pid); continue; }
            hubIngest (pid, msg);
            auto& pr = peers[pid];
            if (now - pr.lastFull >= 100)   // whole console at most 10x a second per copy
            {
                pr.lastFull = now;
                hubBuildMixer();
                const auto out = mixerJson (pr.patchRev);
                pr.patchRev = juce::jmax (pr.patchRev, patch.rev); // sent; resent only if it changes again
                hubSocket->write (ip, fromPort, out.toRawUTF8(), (int) out.getNumBytesAsUTF8());
            }
        }
        hubBuildMixer();
        return;
    }

    client.write ("127.0.0.1", port, report.toRawUTF8(), (int) report.getNumBytesAsUTF8());
    static thread_local char reply[32768];
    while (client.waitUntilReady (true, 0) == 1)
    {
        const int n = client.read (reply, (int) sizeof (reply), false);
        if (n <= 0) break;
        lastReply = now;
        const auto v = juce::JSON::parse (juce::String::fromUTF8 (reply, n));
        if (auto* arr = v["m"].getArray())
        {
            std::vector<Strip> mix;
            for (auto& e : *arr)
                if (auto* f = e.getArray(); f != nullptr && f->size() >= 10)
                {
                    Strip s;
                    s.ch = (int) (*f)[0]; s.name = (*f)[1].toString(); s.peak = (float) (double) (*f)[2]; s.clip = (int) (*f)[3] != 0;
                    s.id = (*f)[4].toString(); s.mine = s.id == id; s.peak3 = (float) (double) (*f)[5]; s.rms3 = (float) (double) (*f)[6];
                    s.dc = (float) (double) (*f)[7]; s.hum = (float) (double) (*f)[8]; s.humHz = (int) (*f)[9];
                    if (s.ch > 0) mix.push_back (s);
                }
            mixer = std::move (mix);
            adoptDesk (v["desk"]);
            adoptPatch (v["prev"], v["patch"]);
            hubPatchRev = (juce::int64) v["prev"];
        }
    }
    // Hub gone (its track was deleted or the session closed): take over.
    if (now - lastReply > hubLostMs && now - lastHubTry > 1000) tryBecomeHub();
}

void DeskTwin::getStateInformation (juce::MemoryBlock& dest)
{
    juce::ValueTree t ("DeskTwin");
    t.setProperty ("ch", deskChannel->get(), nullptr);
    t.setProperty ("name", getManualName(), nullptr);
    t.setProperty ("deskName", desk.name, nullptr);
    t.setProperty ("deskCh", desk.ch, nullptr);
    t.setProperty ("deskRev", desk.rev, nullptr);
    t.setProperty ("patch", patch.toText(), nullptr);
    t.setProperty ("patchRev", patch.rev, nullptr);
    copyXmlToBinary (*t.createXml(), dest);
}

void DeskTwin::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        const auto t = juce::ValueTree::fromXml (*xml);
        *deskChannel = juce::jlimit (0, 128, (int) t.getProperty ("ch", 0));
        setManualName (t.getProperty ("name", "").toString());
        if ((int) t.getProperty ("deskCh", 0) > 0)
            desk = { t.getProperty ("deskName", "").toString(), (int) t.getProperty ("deskCh"), (juce::int64) t.getProperty ("deskRev", 0) };
        if (t.hasProperty ("patch")) { patch = Patch::fromText (t.getProperty ("patch").toString()); patch.rev = (juce::int64) t.getProperty ("patchRev", 0); }
    }
}

juce::AudioProcessorEditor* DeskTwin::createEditor() { return new DeskTwinEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DeskTwin(); }
