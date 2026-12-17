#pragma once
#include "PluginProcessor.h"

// Silver knurled knob, amber tab buttons, dark combo boxes.
class DeskTwinLook final : public juce::LookAndFeel_V4
{
public:
    DeskTwinLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
};

// Mixer page: one strip per console channel (dim when no DeskTwin is on that channel's track).
class MixerStrips final : public juce::Component
{
public:
    static constexpr int stripW = 58;
    void setData (const std::vector<DeskTwin::Strip>&, int deskChannels);
    void paint (juce::Graphics&) override;
    int linkedCount() const { return linked; }
    const std::vector<DeskTwin::Strip>& data() const { return strips; }

private:
    std::vector<DeskTwin::Strip> strips; // indexed by channel - 1; empty name + ch 0 = no plugin
    int linked = 0;
    std::map<int, juce::uint32> clipAt;
    std::map<int, std::pair<float, juce::uint32>> hold;
};

// Signal-flow page: the whole setup as five blocks, then one lane per linked track, problems first.
class FlowView final : public juce::Component
{
public:
    void setData (const std::vector<DeskTwin::Strip>&, const juce::String& deskName);
    void paint (juce::Graphics&) override;
    static constexpr int mapH = 150, laneH = 92;

private:
    std::vector<DeskTwin::Strip> strips;
    juce::String desk;
};

class DeskTwinEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DeskTwinEditor (DeskTwin&);
    ~DeskTwinEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    static juce::Colour meterColour (bool clipping); // red while a clip is held, green otherwise
    enum Page { mixerPage, flowPage, trackPage, consolePage };
    void showPage (Page);
    Page currentPage() const { return page; }
    MixerStrips& getStrips() { return strips; }

private:
    void timerCallback() override;
    void paintWood (juce::Graphics&, juce::Rectangle<float>, int seed) const;
    void paintTrackPage (juce::Graphics&, juce::Rectangle<float>);
    void paintConsolePage (juce::Graphics&, juce::Rectangle<float>);
    juce::Rectangle<float> faceArea() const;
    void fillModels();
    void fillSizes();

    DeskTwin& proc;
    DeskTwinLook look;
    juce::TextButton tabs[4] { juce::TextButton ("MIXER"), juce::TextButton ("SIGNAL FLOW"), juce::TextButton ("THIS TRACK"), juce::TextButton ("CONSOLE") };
    juce::Viewport mixView, flowViewport;
    MixerStrips strips;
    FlowView flow;
    juce::Slider channel { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::SliderParameterAttachment attach;
    juce::TextEditor manualName;
    juce::ComboBox maker, model, size;
    juce::Slider customCh { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::TextButton useConsole { "USE THIS CONSOLE" }, useCustom { "USE CUSTOM SIZE" };
    std::vector<int> modelIndex;
    Page page = mixerPage;
    float shown = -120.0f, hold = -120.0f;
    juce::uint32 holdAt = 0, clipAt = 0;
    float hue = 0.0f;
};
