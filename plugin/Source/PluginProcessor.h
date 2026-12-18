#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <map>

// DeskTwin: a pass-through insert. Each copy measures its track and reports to one "hub" copy
// (whichever bound 127.0.0.1:47800 first); the hub hands every copy the whole console back.
// If the hub copy is removed, another copy takes over. Works across processes (e.g. sandboxed hosts).
class DeskTwin final : public juce::AudioProcessor, private juce::Timer
{
public:
    static constexpr int port = 47800;

    struct Desk { juce::String name; int ch = 0; juce::int64 rev = 0; bool isSet() const { return ch > 0; } };
    struct Strip
    {
        int ch = 0; juce::String id, name;
        float peak = -120.0f, peak3 = -120.0f, rms3 = -120.0f, dc = 0.0f, hum = 0.0f; int humHz = 0;
        bool clip = false, mine = false;
    };
    struct Verdict { int level = 0; int node = -1; juce::String title, hint; }; // level 0 ok, 1 check, 2 problem

    // Patch bay map, shared by every copy like the console. A layout fills every channel; per-channel edits override it.
    enum Normal { noBay = 0, normalled, halfNormalled, notNormalled };
    struct PatchEdit { int input = 0; juce::String jack; int normal = -1; };  // 0 / empty / -1 = use the layout
    struct Patch
    {
        int mode = noBay, perRow = 24, firstRow = 1, firstInput = 1;
        std::map<int, PatchEdit> edits;
        juce::int64 rev = 0;
        bool operator== (const Patch& o) const { return toText() == o.toText(); }
        juce::String toText() const;
        static Patch fromText (const juce::String&);
    };
    struct PatchPoint { int input = 0; juce::String jack; int normal = noBay; };
    static PatchPoint patchFor (const Patch&, int ch);
    static juce::String normalName (int);
    static juce::String patchAdvice (const Verdict&, const PatchPoint&); // extra hint naming the patch point, or empty
    static const juce::StringArray& flowNodes();
    static Verdict judge (const Strip&);

    DeskTwin();
    ~DeskTwin() override;

    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void prepareToPlay (double sr, int) override { sampleRate = sr; }
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DeskTwin"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    void updateTrackProperties (const TrackProperties&) override;

    juce::AudioParameterInt* deskChannel = nullptr; // 0 = Auto

    // Message-thread API for the editor.
    juce::String getTrackName() const;
    bool hostSendsName() const;
    juce::String getManualName() const;
    void setManualName (const juce::String&);
    float getLastPeakDb() const { return lastPeakDb; }
    const std::vector<Strip>& getMixer() const { return mixer; }
    const Desk& getDesk() const { return desk; }
    void setDesk (const juce::String& name, int channels);
    const Patch& getPatch() const { return patch; }
    void setPatch (Patch);
    bool isHub() const { return hubSocket != nullptr; }
    bool linked() const { return isHub() || juce::Time::getMillisecondCounter() - lastReply < 1500; }
    const juce::String& getId() const { return id; }

    // Exposed for the self-test.
    static juce::String makeReport (const juce::String& id, const juce::String& name, int wantCh, const Strip& stats, const Desk&, bool bye,
                                    const Patch* patch = nullptr, bool withPatch = false);
    static float toDb (float g) { return g > 0.0f ? juce::Decibels::gainToDecibels (g, -120.0f) : -120.0f; }
    void tickForTest() { timerCallback(); }

private:
    struct Peer { juce::String name; int wantCh = 0, ch = 0; Strip s; juce::uint32 seen = 0, lastFull = 0, clipAt = 0; juce::int64 patchRev = 0; };

    void timerCallback() override;
    void measure();
    void tryBecomeHub();
    void hubIngest (const juce::String& peerId, const juce::var& msg);
    void hubAssign (Peer&, const juce::String& peerId);
    void hubBuildMixer();
    juce::String mixerJson (juce::int64 peerPatchRev) const;
    void adoptDesk (const juce::var& d);
    void adoptPatch (const juce::var& rev, const juce::var& text);

    const juce::String id = juce::Uuid().toString();
    double sampleRate = 48000.0;

    mutable juce::CriticalSection nameLock;
    juce::String trackName, manualName;

    // Audio thread -> message thread.
    std::atomic<float> peak { 0.0f }, sumSq { 0.0f }, sum { 0.0f };
    std::atomic<int> samples { 0 };
    juce::AbstractFifo fifo { 16384 };
    std::vector<float> fifoBuf = std::vector<float> (16384);

    // Message thread only.
    float lastPeakDb = -120.0f;
    std::vector<float> peakHist, powHist;   // last 3 s, one entry per tick
    std::vector<float> humBuf = std::vector<float> (8192); int humPos = 0, humFill = 0, humTick = 0;
    Strip mine;
    Desk desk;
    Patch patch;
    juce::int64 hubPatchRev = 0;   // client: newest patch rev the hub has told us about
    juce::DatagramSocket client { false };
    std::unique_ptr<juce::DatagramSocket> hubSocket;
    std::map<juce::String, Peer> peers;
    std::vector<Strip> mixer;
    juce::uint32 lastReply = 0, lastHubTry = 0;
    bool sentBye = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DeskTwin)
};
