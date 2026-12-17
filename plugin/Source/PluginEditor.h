#pragma once
#include "PluginProcessor.h"

// Silver knurled knob with a coloured arc, for the desk-channel control.
class SilverKnobLook final : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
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

private:
    void timerCallback() override;
    void paintWood (juce::Graphics&, juce::Rectangle<float>, int seed) const;

    DeskTwinLink& proc;
    SilverKnobLook look;
    juce::Slider channel { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::SliderParameterAttachment attach;
    float shown = -120.0f, hold = -120.0f;
    juce::uint32 holdAt = 0, clipAt = 0;
    float hue = 0.0f;
};
