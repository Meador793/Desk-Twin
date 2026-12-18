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
    void setData (const std::vector<DeskTwin::Strip>&);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    int inUseCount() const { return inUse; }
    const std::vector<DeskTwin::Strip>& data() const { return strips; }
    std::function<void (int ch)> onNameClicked;

private:
    std::vector<DeskTwin::Strip> strips; // indexed by channel - 1
    int inUse = 0;
    std::map<int, juce::uint32> clipAt;
    std::map<int, std::pair<float, juce::uint32>> hold;
};

// Signal-flow page: the whole setup as five blocks, then one lane per channel in use, problems first.
class FlowView final : public juce::Component
{
public:
    void setData (const std::vector<DeskTwin::Strip>&, const juce::String& deskName, const DeskTwin::Patch&,
                  const std::vector<DeskTwin::Issue>& setupIssues = {});
    void paint (juce::Graphics&) override;
    static constexpr int mapH = 150, laneH = 106, issueH = 50;
    int issuesHeight() const { return issues.empty() ? 0 : 30 + (int) issues.size() * issueH + 8; }

private:
    std::vector<DeskTwin::Strip> strips;
    juce::String desk;
    int unused = 0;
    DeskTwin::Patch patch;
    std::vector<DeskTwin::Issue> issues;
};

// Patch bay page: four quick-setup choices fill every channel; the list below shows each channel's
// patch point and interface input, and any cell can be typed over for channels wired differently.
class PatchBayPage final : public juce::Component
{
public:
    explicit PatchBayPage (DeskTwin&);
    ~PatchBayPage() override;
    void refresh();                 // call from the editor timer
    void paint (juce::Graphics&) override;
    void resized() override;
    void showBay (bool);            // virtual patch bay vs. editable list
    static constexpr int rowH = 30, setupH = 92;

    // Bay geometry: a jack is (row pair index, jack index), both from 0. {-1, -1} = not on the bay.
    static juce::Point<int> parseJack (const juce::String& jack, const DeskTwin::Patch&);
    static juce::Point<int> outJack (const DeskTwin::Patch&, int ch);     // top jack: console channel out
    static juce::Point<int> inJack (const DeskTwin::Patch&, int input);   // bottom jack: feeds this interface input
    static bool needsCable (const DeskTwin::Patch&, int ch);

private:
    struct BayView;
    std::unique_ptr<BayView> bay;
    juce::Viewport bayScroll;
    juce::TextButton bayButton { "BAY VIEW" }, listButton { "LIST" };
    struct Row final : public juce::Component
    {
        int ch = 0;
        juce::Label chLabel;
        juce::TextEditor name, jack, input;
        juce::ComboBox normal;
        juce::TextButton gear;
        void resized() override;
    };
    void rebuildRows();
    void loadFromPatch();
    void commit();                  // UI -> processor
    void gearMenu (int ch);         // add/remove outboard units on a channel's chain

    DeskTwin& proc;
    juce::ComboBox mode, perRow;
    juce::Slider firstRow { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft },
                 firstInput { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::TextButton clearEdits { "CLEAR CHANGES" };
    juce::Viewport view;
    juce::Component list;
    std::vector<std::unique_ptr<Row>> rows;
    juce::int64 shownRev = -1;
    int shownChannels = -1;
    bool loading = false;
};

class DeskTwinEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DeskTwinEditor (DeskTwin&);
    ~DeskTwinEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    static juce::Colour meterColour (bool clipping); // red while a clip is held, green otherwise
    enum Page { mixerPage, flowPage, patchPage, consolePage, inputPage };
    void showPage (Page);
    Page currentPage() const { return page; }
    MixerStrips& getStrips() { return strips; }
    PatchBayPage& patchBayPage() { return patchBay; }

private:
    void timerCallback() override;
    void paintWood (juce::Graphics&, juce::Rectangle<float>, int seed) const;
    void paintInputPage (juce::Graphics&, juce::Rectangle<float>);
    void renameChannel (int ch);
    void paintConsolePage (juce::Graphics&, juce::Rectangle<float>);
    juce::Rectangle<float> faceArea() const;
    void fillModels();
    void fillSizes();

    DeskTwin& proc;
    DeskTwinLook look;
    static constexpr int numTabs = 5;
    juce::TextButton tabs[numTabs] { juce::TextButton ("MIXER"), juce::TextButton ("SIGNAL FLOW"), juce::TextButton ("PATCH BAY"), juce::TextButton ("CONSOLE"), juce::TextButton ("INPUT") };
    juce::Viewport mixView, flowViewport;
    MixerStrips strips;
    FlowView flow;
    PatchBayPage patchBay { proc };
    juce::TextButton useInterface { "AUDIO INTERFACE" }, useTrack { "THIS TRACK'S CHANNELS" };
    juce::AudioDeviceSelectorComponent deviceSelector { proc.getDeviceManager(), 1, DeskTwin::maxInputs, 0, 0, false, false, false, false };
    juce::ComboBox maker, model, size;
    juce::Slider customCh { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::TextButton useConsole { "USE THIS CONSOLE" }, useCustom { "USE CUSTOM SIZE" };
    std::vector<int> modelIndex;
    Page page = mixerPage;
    float hue = 0.0f;
};
