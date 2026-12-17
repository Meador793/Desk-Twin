// Self-test + screenshot: checks the UDP message and meter colour rule, then renders the editor to a PNG.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

static int fail (const char* what) { std::fprintf (stderr, "FAIL: %s\n", what); return 1; }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;

    auto v = juce::JSON::parse (DeskTwinLink::makeMessage ("abc", "Kick In", 0xffe5484d, true, 3, -12.34f, -20.0f, false));
    if (v["name"].toString() != "Kick In") return fail ("name");
    if ((int) v["ch"] != 3) return fail ("ch");
    if (v["colour"].toString() != "#e5484d") return fail ("colour");
    if (std::abs ((double) v["peak"] + 12.3) > 0.01) return fail ("peak rounding");
    auto bye = juce::JSON::parse (DeskTwinLink::makeMessage ("abc", "x", 0, false, 0, 0, 0, true));
    if (! (bool) bye["bye"] || bye.hasProperty ("name")) return fail ("bye");
    if (DeskTwinLinkEditor::meterColour (true) == DeskTwinLinkEditor::meterColour (false)) return fail ("meter colours");
    if (DeskTwinLinkEditor::meterColour (true).getRed() < 200 || DeskTwinLinkEditor::meterColour (false).getGreen() < 200) return fail ("red/green");

    DeskTwinLink p;
    juce::AudioProcessor::TrackProperties tp; tp.name = "Snare Top"; tp.colourARGB = 0xffe5484d;
    p.updateTrackProperties (tp);
    *p.deskChannel = 3;
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());

    const float level = argc > 2 ? juce::String (argv[2]).getFloatValue() : 0.45f;
    for (int k = 0; k < 12; ++k)
    {
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
        for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, level * std::sin (0.05f * (float) i));
        p.processBlock (b, m);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (60);
    }
    if (argc > 1)
    {
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        juce::File f (argv[1]); f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    }
    std::puts ("plugin self-test passed");
    return 0;
}
