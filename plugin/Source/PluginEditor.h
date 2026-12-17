#pragma once
#include "PluginProcessor.h"

// Silver knurled knob with a coloured arc, for the desk-channel control.
class SilverKnobLook final : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
};

// The mixer page: one strip per channel, scrolls sideways inside a Viewport.
class MixerStrips final : public juce::Component
{
public:
    static constexpr int stripW = 58;
    void setData (std::vector<DeskTwinLink::Strip> s);
    void paint (juce::Graphics&) override;
    const std::vector<DeskTwinLink::Strip>& data() const { return strips; }

private:
    std::vector<DeskTwinLink::Strip> strips;
    std::map<int, juce::uint32> clipAt;
    std::map<int, std::pair<float, juce::uint32>> hold;
};

class DeskTwinLinkEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DeskTwinLinkEditor (DeskTwinLink&);
    ~DeskTwinLinkEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    // Meter colour rule, checked by the self-test: red while a clip is held, green otherwise.
    static juce::Colour meterColour (bool clipping);
    void showMixer (bool mixer);
    MixerStrips& getStrips() { return strips; }

private:
    void timerCallback() override;
    void paintWood (juce::Graphics&, juce::Rectangle<float>, int seed) const;
    void paintTrackPage (juce::Graphics&, juce::Rectangle<float> page);
    juce::Rectangle<float> faceArea() const;

    DeskTwinLink& proc;
    SilverKnobLook look;
    juce::TextButton mixerTab { "MIXER" }, trackTab { "THIS TRACK" };
    juce::Viewport view;
    MixerStrips strips;
    juce::Slider channel { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::SliderParameterAttachment attach;
    juce::TextEditor manualName;
    bool mixerPage = true;
    float shown = -120.0f, hold = -120.0f;
    juce::uint32 holdAt = 0, clipAt = 0;
    float hue = 0.0f;
};
