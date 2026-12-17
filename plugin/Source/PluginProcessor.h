#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

// Pass-through insert: measures the track's level and reports it, with the DAW's track name,
// to the DeskTwin app over UDP on this computer (127.0.0.1:47800), 20 times a second.
class DeskTwinLink final : public juce::AudioProcessor, private juce::Timer
{
public:
    struct Strip { int ch = 0; juce::String name; float peakDb = -120.0f; bool clip = false; bool mine = false; };

    static constexpr int port = 47800;

    DeskTwinLink();
    ~DeskTwinLink() override;

    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DeskTwin Link"; }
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

    juce::AudioParameterInt* deskChannel = nullptr; // 0 = let DeskTwin assign

    // Every channel for the mixer page: from the DeskTwin app when it's running, otherwise
    // from the DeskTwin Link instances loaded in this DAW process.
    std::vector<Strip> getMixer() const;
    juce::String getDeskName() const;
    bool mixerFromApp() const;
    static std::vector<Strip> parseMixerReply (const juce::String& json, const juce::String& myId, juce::String* deskName = nullptr);
    juce::String getTrackName() const;          // host's name, or the typed one if the host sends none
    bool hostSendsName() const;
    juce::String getManualName() const;
    void setManualName (const juce::String&);
    float getLastPeakDb() const { return lastPeakDb.load(); }
    bool appSeen() const { return juce::Time::getMillisecondCounter() - lastAck.load() < 2000; }

    // Builds the JSON message; static so it can be checked without a host.
    static juce::String makeMessage (const juce::String& id, const juce::String& name, juce::uint32 argb,
                                     bool hasColour, int ch, float peakDb, float rmsDb, bool bye);
    static float toDb (float gain) { return gain > 0.0f ? juce::Decibels::gainToDecibels (gain, -120.0f) : -120.0f; }

private:
    void timerCallback() override;
    void send (bool bye);

    const juce::String id = juce::Uuid().toString();
    juce::DatagramSocket socket { false };
    mutable juce::CriticalSection nameLock;
    juce::String trackName, manualName;
    juce::uint32 trackColour = 0;
    bool hasColour = false;

    std::atomic<float> peak { 0.0f }, sumSq { 0.0f }, lastPeakDb { -120.0f };
    std::atomic<int> samples { 0 };
    std::atomic<juce::uint32> lastAck { 0 };

    mutable juce::CriticalSection mixLock;
    std::vector<Strip> appMix;
    juce::String appDesk;
    juce::uint32 appMixAt = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DeskTwinLink)
};
