// Self-test + screenshots: checks the UDP messages and meter colour rule, then renders both pages to PNGs.
// Usage: DeskTwinSnapshot <out-prefix>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

static int fail (const char* what) { std::fprintf (stderr, "FAIL: %s\n", what); return 1; }

static void save (juce::Component& c, const juce::String& path)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f);
    juce::File f (path); f.deleteFile();
    juce::FileOutputStream out (f);
    juce::PNGImageFormat().writeImageToStream (img, out);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;

    auto v = juce::JSON::parse (DeskTwinLink::makeMessage ("abc", "Kick In", 0xffe5484d, true, 3, -12.34f, -20.0f, false));
    if (v["name"].toString() != "Kick In" || (int) v["ch"] != 3 || v["colour"].toString() != "#e5484d") return fail ("message fields");
    if (std::abs ((double) v["peak"] + 12.3) > 0.01) return fail ("peak rounding");
    auto bye = juce::JSON::parse (DeskTwinLink::makeMessage ("abc", "x", 0, false, 0, 0, 0, true));
    if (! (bool) bye["bye"] || bye.hasProperty ("name")) return fail ("bye");
    if (DeskTwinLinkEditor::meterColour (true).getRed() < 200 || DeskTwinLinkEditor::meterColour (false).getGreen() < 200) return fail ("red/green");

    juce::String desk;
    auto mix = DeskTwinLink::parseMixerReply (R"({"m":[[1,"Kick In",-12,0,"me"],[2,"Snare",0.2,1,"x"],[0,"bad",0,0],[3]],"desk":"SSL Origin"})", "me", &desk);
    if (mix.size() != 2 || ! mix[0].mine || mix[1].mine || ! mix[1].clip || mix[0].name != "Kick In" || desk != "SSL Origin") return fail ("mixer reply");
    if (! DeskTwinLink::parseMixerReply ("ok", "me").empty() || ! DeskTwinLink::parseMixerReply ("{garbage", "me").empty()) return fail ("bad reply");

    {   // Partial host updates (Ableton) must not wipe the name; typed name only used when the host sends none.
        DeskTwinLink t;
        t.setManualName ("Typed");
        if (t.getTrackName() != "Typed" || t.hostSendsName()) return fail ("manual name fallback");
        juce::AudioProcessor::TrackProperties a; a.name = juce::String ("Kick In"); t.updateTrackProperties (a);
        juce::AudioProcessor::TrackProperties b; b.colourARGB = 0xff00ff00; t.updateTrackProperties (b);
        if (t.getTrackName() != "Kick In") return fail ("partial update kept name");
        *t.deskChannel = 7;
        juce::MemoryBlock mb; t.getStateInformation (mb);
        DeskTwinLink u; u.setStateInformation (mb.getData(), (int) mb.getSize());
        if (u.deskChannel->get() != 7 || u.getManualName() != "Typed") return fail ("state round trip");
        juce::MemoryBlock old; juce::MemoryOutputStream (old, false).writeInt (5);
        DeskTwinLink w; w.setStateInformation (old.getData(), (int) old.getSize());
        if (w.deskChannel->get() != 5) return fail ("v1.0.0 state");
    }

    // A small session: several instances in this process feed the mixer page.
    const std::vector<std::pair<const char*, float>> tracks { { "Kick In", 0.4f }, { "Kick Out", 0.3f }, { "Snare Top", 0.6f }, { "Snare Btm", 0.2f },
                                                              { "Hat", 0.15f }, { "Toms", 0.35f }, { "OH L", 0.5f }, { "OH R", 0.48f },
                                                              { "Bass DI", 1.3f }, { "Gtr 1", 0.25f }, { "Lead Vox", 0.7f }, { "", 0.0f } };
    std::vector<std::unique_ptr<DeskTwinLink>> procs;
    for (size_t i = 0; i < tracks.size(); ++i)
    {
        auto p = std::make_unique<DeskTwinLink>();
        juce::AudioProcessor::TrackProperties tp; tp.name = juce::String (tracks[i].first);
        p->updateTrackProperties (tp);
        procs.push_back (std::move (p));
    }
    auto& me = *procs[2];
    std::unique_ptr<juce::AudioProcessorEditor> ed (me.createEditor());
    for (int k = 0; k < 12; ++k)
    {
        for (size_t i = 0; i < procs.size(); ++i)
        {
            juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
            for (int c = 0; c < 2; ++c) for (int s = 0; s < 512; ++s) b.setSample (c, s, tracks[i].second * std::sin (0.05f * (float) s));
            procs[i]->processBlock (b, m);
        }
        juce::MessageManager::getInstance()->runDispatchLoopUntil (60);
    }
    auto* e = dynamic_cast<DeskTwinLinkEditor*> (ed.get());
    if (e == nullptr || e->getStrips().data().size() != procs.size()) return fail ("mixer page strips");
    if (! e->getStrips().data()[2].mine) return fail ("own strip highlighted");

    if (argc > 1)
    {
        save (*ed, juce::String (argv[1]) + "-mixer.png");
        e->showMixer (false);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (60);
        save (*ed, juce::String (argv[1]) + "-track.png");
    }
    std::puts ("plugin self-test passed");
    return 0;
}
