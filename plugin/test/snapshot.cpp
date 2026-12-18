// Self-test + screenshots for DeskTwin. Usage: DeskTwinSnapshot [out-prefix]
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

static int fail (const char* what) { std::fprintf (stderr, "FAIL: %s\n", what); return 1; }
static void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }

static void save (juce::Component& c, const juce::String& path)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f);
    juce::File f (path); f.deleteFile();
    juce::FileOutputStream out (f);
    juce::PNGImageFormat().writeImageToStream (img, out);
}

static void feed (DeskTwin& p, float level)
{
    juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
    for (int c = 0; c < 2; ++c) for (int s = 0; s < 512; ++s) b.setSample (c, s, level * std::sin (0.05f * (float) s));
    p.processBlock (b, m);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;

    // Report format.
    DeskTwin::Strip st; st.peak = -12.34f; st.peak3 = -10.0f; st.rms3 = -20.0f;
    auto v = juce::JSON::parse (DeskTwin::makeReport ("abc", "Kick In", 3, st, { "SSL Origin", 32, 7 }, false));
    if (v["name"].toString() != "Kick In" || (int) v["ch"] != 3 || std::abs ((double) v["peak"] + 12.3) > 0.01) return fail ("report fields");
    if ((int) v["desk"]["ch"] != 32 || v["desk"]["name"].toString() != "SSL Origin") return fail ("report desk");
    if (! (bool) juce::JSON::parse (DeskTwin::makeReport ("abc", {}, 0, {}, {}, true))["bye"]) return fail ("bye");

    // Signal-flow verdicts.
    auto judgeAt = [] (float p3, float rms = -30.0f, float dc = 0.0f, float hum = 0.0f) { DeskTwin::Strip s; s.peak3 = p3; s.rms3 = rms; s.dc = dc; s.hum = hum; s.humHz = 60; return DeskTwin::judge (s); };
    if (judgeAt (-80).level != 2 || judgeAt (-80).node != 3 || ! judgeAt (-80).title.startsWith ("No signal")) return fail ("no signal");
    if (judgeAt (0.2f).level != 2 || ! judgeAt (0.2f).title.startsWith ("Clipping")) return fail ("clip");
    if (judgeAt (-45).level != 1 || judgeAt (-12).level != 0 || judgeAt (-3).level != 1) return fail ("levels");
    if (judgeAt (-20, -40, 0, 0.8f).node != 0 || judgeAt (-20, -20, 0.05f).title != "DC offset") return fail ("hum / dc");
    if (DeskTwinEditor::meterColour (true).getRed() < 200 || DeskTwinEditor::meterColour (false).getGreen() < 200) return fail ("red/green");

    {   // Patch bay map: layout fills every channel, edits override, text round trip, advice.
        DeskTwin::Patch pm; pm.mode = DeskTwin::normalled; pm.perRow = 24; pm.firstRow = 3; pm.firstInput = 9;
        auto p1 = DeskTwin::patchFor (pm, 1), p30 = DeskTwin::patchFor (pm, 30);
        if (p1.jack != "Row 3, jack 1" || p1.input != 9 || p30.jack != "Row 4, jack 6" || p30.input != 38) return fail ("patch layout");
        pm.edits[5] = { 40, "Row 9, jack 2", DeskTwin::halfNormalled };
        pm.edits[6] = { 0, "Bad;~|chars", -1 };
        const auto back = DeskTwin::Patch::fromText (pm.toText());
        const auto p5 = DeskTwin::patchFor (back, 5);
        if (p5.input != 40 || p5.jack != "Row 9, jack 2" || p5.normal != DeskTwin::halfNormalled) return fail ("patch edit round trip");
        if (DeskTwin::patchFor (back, 6).jack != "Badchars" || back.firstRow != 3 || back.firstInput != 9) return fail ("patch text sanitised");
        if (DeskTwin::Patch::fromText ("garbage").mode != DeskTwin::noBay) return fail ("bad patch text ignored");
        DeskTwin::Strip dead; dead.peak3 = -90.0f;
        const auto adv = DeskTwin::patchAdvice (DeskTwin::judge (dead), p5);
        if (! adv.contains ("Row 9, jack 2") || ! adv.contains ("interface input 40") || ! adv.contains ("bottom jack")) return fail ("patch advice");
        DeskTwin::Strip fine; fine.peak3 = -12.0f;
        if (DeskTwin::patchAdvice (DeskTwin::judge (fine), p5).isNotEmpty()) return fail ("no advice when fine");
        DeskTwin::PatchPoint direct; direct.input = 4;
        if (! DeskTwin::patchAdvice (DeskTwin::judge (dead), direct).contains ("straight to interface input 4")) return fail ("no-bay advice");
    }

    {   // Names, partial updates and saved state.
        DeskTwin t;
        t.setManualName ("Typed");
        if (t.getTrackName() != "Typed" || t.hostSendsName()) return fail ("manual name fallback");
        juce::AudioProcessor::TrackProperties a; a.name = juce::String ("Kick In"); t.updateTrackProperties (a);
        juce::AudioProcessor::TrackProperties b; b.colourARGB = 0xff00ff00; t.updateTrackProperties (b);
        if (t.getTrackName() != "Kick In") return fail ("partial update kept name");
        *t.deskChannel = 7; t.setDesk ("API 2448", 32);
        { DeskTwin::Patch pm; pm.mode = DeskTwin::halfNormalled; pm.edits[3] = { 17, {}, -1 }; t.setPatch (pm); }
        juce::MemoryBlock mb; t.getStateInformation (mb);
        DeskTwin u; u.setStateInformation (mb.getData(), (int) mb.getSize());
        if (u.deskChannel->get() != 7 || u.getManualName() != "Typed" || u.getDesk().ch != 32 || u.getDesk().name != "API 2448") return fail ("state round trip");
        if (u.getPatch().mode != DeskTwin::halfNormalled || DeskTwin::patchFor (u.getPatch(), 3).input != 17 || u.getPatch().rev != t.getPatch().rev) return fail ("patch saved with session");
    }
    pump (2500); // let the copies above time out of any hub

    {   // One hub, shared console, and hand-over when the hub's track is deleted.
        auto a = std::make_unique<DeskTwin>();
        DeskTwin b;
        if (! a->isHub() || b.isHub()) return fail ("only the first copy is the hub");
        b.setDesk ("Trident Series 88", 24);
        for (int k = 0; k < 15; ++k) { feed (*a, 0.3f); feed (b, 0.5f); pump (50); }
        if (a->getMixer().size() != 2 || b.getMixer().size() != 2) return fail ("both copies see both tracks");
        if (a->getDesk().name != "Trident Series 88" || a->getDesk().ch != 24) return fail ("console shared to hub");
        {   // Patch map typed in one copy reaches the other, in both directions.
            DeskTwin::Patch pm; pm.mode = DeskTwin::normalled; pm.firstInput = 5; b.setPatch (pm);
            for (int k = 0; k < 10; ++k) { feed (*a, 0.3f); feed (b, 0.5f); pump (50); }
            if (a->getPatch().mode != DeskTwin::normalled || a->getPatch().firstInput != 5) return fail ("patch shared to hub");
            auto pa = a->getPatch(); pa.edits[2] = { 0, "Row 7, jack 1", -1 }; a->setPatch (pa);
            for (int k = 0; k < 10; ++k) { feed (*a, 0.3f); feed (b, 0.5f); pump (50); }
            if (DeskTwin::patchFor (b.getPatch(), 2).jack != "Row 7, jack 1") return fail ("patch shared from hub");
        }
        int mineCount = 0; for (auto& s : b.getMixer()) mineCount += s.mine ? 1 : 0;
        if (mineCount != 1) return fail ("own strip flagged");
        a.reset();
        for (int k = 0; k < 60 && ! b.isHub(); ++k) pump (50);
        if (! b.isHub()) return fail ("hub hand-over");
        if (b.getDesk().ch != 24) return fail ("console kept after hand-over");
    }
    pump (2500);

    // A session for the screenshots.
    const std::vector<std::pair<const char*, float>> tracks { { "Kick In", 0.4f }, { "Kick Out", 0.3f }, { "Snare Top", 0.6f }, { "Snare Btm", 0.0f },
                                                              { "Hat", 0.15f }, { "Toms", 0.35f }, { "OH L", 0.5f }, { "OH R", 0.48f },
                                                              { "Bass DI", 1.3f }, { "Gtr 1", 0.006f }, { "Lead Vox", 0.7f }, { "", 0.2f } };
    std::vector<std::unique_ptr<DeskTwin>> procs;
    for (auto& t : tracks)
    {
        auto p = std::make_unique<DeskTwin>();
        juce::AudioProcessor::TrackProperties tp; tp.name = juce::String (t.first); p->updateTrackProperties (tp);
        procs.push_back (std::move (p));
    }
    procs[0]->setDesk ("Audient ASP8024-HE", 16);
    {
        DeskTwin::Patch pm; pm.mode = DeskTwin::normalled; pm.perRow = 24; pm.firstRow = 1; pm.firstInput = 1;
        pm.edits[4] = { 0, {}, DeskTwin::notNormalled };   // Snare Btm: always patched
        pm.edits[10] = { 18, "Row 3, jack 2", -1 };        // Gtr 1 re-patched to input 18
        procs[0]->setPatch (pm);
    }
    for (int k = 0; k < 70; ++k) { for (size_t i = 0; i < procs.size(); ++i) feed (*procs[i], tracks[i].second); pump (50); }

    auto& me = *procs[2];
    std::unique_ptr<juce::AudioProcessorEditor> ed (me.createEditor());
    auto* e = dynamic_cast<DeskTwinEditor*> (ed.get());
    if (e == nullptr || e->currentPage() != DeskTwinEditor::mixerPage) return fail ("opens on mixer when a console is set");
    pump (100);
    if (e->getStrips().data().size() != 16 || e->getStrips().linkedCount() != (int) procs.size()) return fail ("mixer shows every console channel");

    if (argc > 1)
    {
        const juce::String pre (argv[1]);
        save (*ed, pre + "-mixer.png");
        e->showPage (DeskTwinEditor::flowPage); pump (100); save (*ed, pre + "-flow.png");
        e->showPage (DeskTwinEditor::trackPage); pump (100); save (*ed, pre + "-track.png");
        e->showPage (DeskTwinEditor::consolePage); pump (100); save (*ed, pre + "-console.png");
        e->showPage (DeskTwinEditor::patchPage); pump (100); save (*ed, pre + "-patch.png");
    }
    std::puts ("plugin self-test passed");
    return 0;
}
