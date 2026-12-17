#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // Instances in this DAW process, for the mixer page when the app isn't running.
    juce::CriticalSection& registryLock() { static juce::CriticalSection l; return l; }
    juce::Array<DeskTwinLink*>& registry() { static juce::Array<DeskTwinLink*> r; return r; }

    // Lock-free accumulate for the audio thread.
    void atomicMax (std::atomic<float>& a, float v) { float c = a.load(); while (v > c && ! a.compare_exchange_weak (c, v)) {} }
    void atomicAdd (std::atomic<float>& a, float v) { float c = a.load(); while (! a.compare_exchange_weak (c, c + v)) {} }
}

DeskTwinLink::DeskTwinLink()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    addParameter (deskChannel = new juce::AudioParameterInt ({ "deskChannel", 1 }, "Desk channel", 0, 128, 0,
                      juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return v == 0 ? juce::String ("Auto") : juce::String (v); })));
    socket.bindToPort (0, "127.0.0.1");
    { const juce::ScopedLock sl (registryLock()); registry().add (this); }
    startTimerHz (20);
}

DeskTwinLink::~DeskTwinLink()
{
    stopTimer();
    { const juce::ScopedLock sl (registryLock()); registry().removeFirstMatchingValue (this); }
    send (true);
}

bool DeskTwinLink::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet();
    return in == l.getMainOutputChannelSet() && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void DeskTwinLink::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    float p = 0.0f, s = 0.0f;
    for (int c = 0; c < buffer.getNumChannels(); ++c)
    {
        const float* d = buffer.getReadPointer (c);
        for (int i = 0; i < buffer.getNumSamples(); ++i) { const float a = std::abs (d[i]); p = juce::jmax (p, a); s += d[i] * d[i]; }
    }
    atomicMax (peak, p);
    atomicAdd (sumSq, s);
    samples += buffer.getNumSamples() * juce::jmax (1, buffer.getNumChannels());
    // Audio passes through untouched.
}

void DeskTwinLink::updateTrackProperties (const TrackProperties& p)
{
    {
        // Some hosts (e.g. Ableton Live) send partial updates, so only replace what was sent.
        const juce::ScopedLock sl (nameLock);
        if (p.name.has_value() && p.name->isNotEmpty()) trackName = *p.name;
        if (p.colourARGB.has_value()) { hasColour = true; trackColour = *p.colourARGB; }
    }
    if (auto* e = getActiveEditor()) e->repaint();
}

juce::String DeskTwinLink::getTrackName() const
{
    const juce::ScopedLock sl (nameLock);
    return trackName.isNotEmpty() ? trackName : manualName;
}

bool DeskTwinLink::hostSendsName() const { const juce::ScopedLock sl (nameLock); return trackName.isNotEmpty(); }
juce::String DeskTwinLink::getManualName() const { const juce::ScopedLock sl (nameLock); return manualName; }
void DeskTwinLink::setManualName (const juce::String& n) { const juce::ScopedLock sl (nameLock); manualName = n.substring (0, 40); }

juce::String DeskTwinLink::makeMessage (const juce::String& id, const juce::String& name, juce::uint32 argb,
                                        bool hasCol, int ch, float peakDb, float rmsDb, bool bye)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("v", 1);
    o->setProperty ("id", id);
    if (bye) { o->setProperty ("bye", true); return juce::JSON::toString (juce::var (o), true); }
    o->setProperty ("name", name);
    if (hasCol) o->setProperty ("colour", "#" + juce::String::toHexString ((int) (argb & 0xffffff)).paddedLeft ('0', 6));
    o->setProperty ("ch", ch);
    o->setProperty ("peak", std::round (peakDb * 10.0f) / 10.0f);
    o->setProperty ("rms", std::round (rmsDb * 10.0f) / 10.0f);
    return juce::JSON::toString (juce::var (o), true);
}

void DeskTwinLink::send (bool bye)
{
    const float p = peak.exchange (0.0f), s = sumSq.exchange (0.0f);
    const int n = samples.exchange (0);
    const float pDb = toDb (p), rDb = toDb (n > 0 ? std::sqrt (s / (float) n) : 0.0f);
    lastPeakDb = pDb;

    juce::String name; juce::uint32 col; bool hc;
    { const juce::ScopedLock sl (nameLock); name = trackName.isNotEmpty() ? trackName : manualName; col = trackColour; hc = hasColour; }

    const auto msg = makeMessage (id, name, col, hc, deskChannel->get(), pDb, rDb, bye);
    socket.write ("127.0.0.1", port, msg.toRawUTF8(), (int) msg.getNumBytesAsUTF8());

    // The app answers each message ("ok", or the whole mixer as JSON); any reply means it's running.
    static thread_local char reply[16384];
    while (socket.waitUntilReady (true, 0) == 1)
    {
        const int n = socket.read (reply, (int) sizeof (reply), false);
        if (n <= 0) break;
        lastAck = juce::Time::getMillisecondCounter();
        if (reply[0] != '{') continue;
        juce::String desk;
        auto mix = parseMixerReply (juce::String::fromUTF8 (reply, n), id, &desk);
        const juce::ScopedLock sl (mixLock);
        appMix = std::move (mix); appDesk = desk; appMixAt = lastAck.load();
    }
}

void DeskTwinLink::timerCallback() { send (false); }

std::vector<DeskTwinLink::Strip> DeskTwinLink::parseMixerReply (const juce::String& json, const juce::String& myId, juce::String* deskName)
{
    std::vector<Strip> out;
    const auto v = juce::JSON::parse (json);
    if (deskName != nullptr) *deskName = v["desk"].toString();
    if (auto* arr = v["m"].getArray())
        for (auto& e : *arr)
            if (auto* f = e.getArray(); f != nullptr && f->size() >= 4)
            {
                Strip s;
                s.ch = (int) (*f)[0];
                s.name = (*f)[1].toString().substring (0, 24);
                s.peakDb = (float) (double) (*f)[2];
                s.clip = (int) (*f)[3] != 0;
                s.mine = f->size() > 4 && myId.isNotEmpty() && (*f)[4].toString() == myId;
                if (s.ch > 0) out.push_back (s);
            }
    return out;
}

bool DeskTwinLink::mixerFromApp() const
{
    const juce::ScopedLock sl (mixLock);
    return appSeen() && juce::Time::getMillisecondCounter() - appMixAt < 1500;
}

juce::String DeskTwinLink::getDeskName() const
{
    const juce::ScopedLock sl (mixLock);
    return mixerFromApp() ? appDesk : juce::String();
}

std::vector<DeskTwinLink::Strip> DeskTwinLink::getMixer() const
{
    if (mixerFromApp()) { const juce::ScopedLock sl (mixLock); return appMix; }

    std::vector<Strip> out;
    const juce::ScopedLock sl (registryLock());
    int next = 1;
    for (auto* p : registry())
    {
        Strip s;
        s.ch = p->deskChannel->get() > 0 ? p->deskChannel->get() : next;
        next = juce::jmax (next, s.ch) + 1;
        s.name = p->getTrackName();
        s.peakDb = p->getLastPeakDb();
        s.clip = s.peakDb > -0.5f;
        s.mine = p == this;
        out.push_back (s);
    }
    std::sort (out.begin(), out.end(), [] (const Strip& a, const Strip& b) { return a.ch < b.ch; });
    return out;
}

void DeskTwinLink::getStateInformation (juce::MemoryBlock& dest)
{
    juce::ValueTree t ("DeskTwinLink");
    t.setProperty ("ch", deskChannel->get(), nullptr);
    t.setProperty ("name", getManualName(), nullptr);
    copyXmlToBinary (*t.createXml(), dest);
}

void DeskTwinLink::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        const auto t = juce::ValueTree::fromXml (*xml);
        *deskChannel = juce::jlimit (0, 128, (int) t.getProperty ("ch", 0));
        setManualName (t.getProperty ("name", "").toString());
    }
    else if (size >= 4) // sessions saved by version 1.0.0
        *deskChannel = juce::jlimit (0, 128, (int) juce::MemoryInputStream (data, (size_t) size, false).readInt());
}

juce::AudioProcessorEditor* DeskTwinLink::createEditor() { return new DeskTwinLinkEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DeskTwinLink(); }
