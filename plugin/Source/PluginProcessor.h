#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <map>

// DeskTwin: insert it once and it meters every console channel.
// It listens either to the audio interface's inputs directly (alongside the DAW) or to the channels of the
// multichannel track it sits on. The console and patch bay map turn interface inputs into console channels.
// Audio on the track passes through untouched.
class DeskTwin final : public juce::AudioProcessor, private juce::Timer, private juce::AudioIODeviceCallback
{
public:
    static constexpr int maxInputs = 128;
    enum Source { interfaceSource = 0, trackSource };

    struct Desk { juce::String name; int ch = 0; juce::int64 rev = 0; bool isSet() const { return ch > 0; } };
    struct Strip   // one per console channel
    {
        int ch = 0, input = 0; juce::String name;
        float peak = -120.0f, peak3 = -120.0f, rms3 = -120.0f, dc = 0.0f, hum = 0.0f; int humHz = 0;
        bool clip = false;
        bool connected = false;   // its interface input exists in the current source
        bool inUse = false;       // see buildMixer(): signal heard, desk hiss, set up on the bay or with gear, or named
        bool hadSignal = false;   // had real signal earlier this session (so going quiet is a drop-out)
        bool hiss = false;        // only desk/preamp noise arrives: the path is live, nothing is playing
    };
    struct Verdict { int level = 0; int node = -1; juce::String title, hint; }; // level 0 ok, 1 check, 2 problem
    static const juce::StringArray& flowNodes();
    static Verdict judge (const Strip&);

    // Patch bay map. A layout fills every channel; per-channel edits override it.
    enum Normal { noBay = 0, normalled, halfNormalled, notNormalled };
    struct PatchEdit
    {
        int input = 0; juce::String jack; int normal = -1;   // 0 / empty / -1 = use the layout
        juce::StringArray gear;                               // outboard chain, in signal order (Gear.h ids)
        bool isEmpty() const { return input <= 0 && jack.isEmpty() && normal < 0 && gear.isEmpty(); }
    };
    struct Patch
    {
        int mode = noBay, perRow = 24, firstRow = 1, firstInput = 1;
        std::map<int, PatchEdit> edits;
        juce::int64 rev = 0;
        bool operator== (const Patch& o) const { return toText() == o.toText(); }
        juce::String toText() const;
        static Patch fromText (const juce::String&);
    };
    struct PatchPoint { int input = 0; juce::String jack; int normal = noBay; juce::StringArray gear; };
    static PatchPoint patchFor (const Patch&, int ch);
    static juce::String normalName (int);
    static juce::String patchAdvice (const Verdict&, const PatchPoint&); // extra hint naming the patch point, or empty

    DeskTwin();
    ~DeskTwin() override;

    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void prepareToPlay (double sr, int) override { hostRate = sr; }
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

    // Message-thread API for the editor.
    const std::vector<Strip>& getMixer() const { return mixer; }
    const Desk& getDesk() const { return desk; }
    void setDesk (const juce::String& name, int channels);
    const Patch& getPatch() const { return patch; }
    void setPatch (Patch);
    juce::String getChannelName (int ch) const;
    void setChannelName (int ch, const juce::String&);
    int getSource() const { return source.load(); }
    void setSource (int);
    juce::AudioDeviceManager& getDeviceManager() { return devices; }
    int getNumInputs() const { return numInputs.load(); }
    juce::String getInputStatus() const;   // one line for the INPUT page
    bool receiving() const;                // audio arrived in the last second

    int uiWidth = 1200, uiHeight = 720;    // editor size, saved with the session

    // Setup check: mistakes found by comparing the user's setup (console, patch bay, gear) with what the
    // interface actually hears, each with a suggested fix.
    struct Issue { int level = 1; juce::String title, fix; std::vector<int> channels, inputs; };
    std::vector<Issue> checkSetup() const;
    float inputPeak3 (int input) const;    // loudest peak on an interface input over the last 3 s (dBFS)

    // Exposed for the self-test.
    static float toDb (float g) { return g > 0.0f ? juce::Decibels::gainToDecibels (g, -120.0f) : -120.0f; }
    void tickForTest() { timerCallback(); }
    void advanceClockForTest (juce::uint32 ms) { clockOffset += ms; }

private:
    void timerCallback() override;
    void audioDeviceIOCallbackWithContext (const float* const* in, int numIn, float* const* out, int numOut, int n,
                                           const juce::AudioIODeviceCallbackContext&) override;
    void audioDeviceAboutToStart (juce::AudioIODevice*) override;
    void audioDeviceStopped() override {}
    void capture (const float* const* data, int chans, int n, double rate);   // audio thread
    void openInterface();
    void closeInterface();
    void measure();
    void buildMixer();

    // Audio thread -> message thread.
    std::array<std::atomic<float>, maxInputs> peak {}, sumSq {}, sum {};
    std::atomic<int> samples { 0 }, numInputs { 0 }, source { interfaceSource };
    std::atomic<double> captureRate { 48000.0 };
    std::atomic<juce::uint32> lastAudio { 0 };
    juce::AbstractFifo fifo { 16384 };
    juce::AudioBuffer<float> fifoBuf { maxInputs, 16384 };

    // Message thread only.
    double hostRate = 0.0;
    juce::AudioDeviceManager devices;
    std::unique_ptr<juce::XmlElement> savedDevice;
    bool deviceOpen = false;
    juce::String deviceError;
    struct Meter { std::vector<float> peakHist, powHist; float peak = -120.0f, dc = 0.0f, hum = 0.0f; int humHz = 0; bool seen = false; juce::uint32 clipAt = 0; };
    std::array<Meter, maxInputs> meters;
    juce::AudioBuffer<float> humBuf { maxInputs, 8192 };
    int humPos = 0, humFill = 0, humTick = 0;
    Desk desk;
    Patch patch;
    std::map<int, juce::String> names;
    std::array<bool, maxInputs + 1> chHeard {};   // per console channel: had signal while its input was its own
    std::array<juce::uint32, maxInputs + 1> chFirstAt {}, chLastAt {};   // when it first / last had signal (ms)
    juce::uint32 clockOffset = 0;
    juce::uint32 nowMs() const { return juce::Time::getMillisecondCounter() + clockOffset; }
    std::vector<Strip> mixer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DeskTwin)
};
