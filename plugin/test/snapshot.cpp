// Self-test + screenshots for DeskTwin. Usage: DeskTwinSnapshot [out-prefix]
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/Gear.h"
#include <set>

static int fail (const char* what) { std::fprintf (stderr, "FAIL: %s\n", what); return 1; }
static void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }

static void save (juce::Component& c, const juce::String& path)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f);
    juce::File f (path); f.deleteFile();
    juce::FileOutputStream out (f);
    juce::PNGImageFormat().writeImageToStream (img, out);
}

// One block of test signal on a multichannel track: channel c gets levels[c].
static void feed (DeskTwin& p, const std::vector<float>& levels)
{
    juce::AudioBuffer<float> b ((int) levels.size(), 512); juce::MidiBuffer m;
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int s = 0; s < 512; ++s) b.setSample (c, s, levels[(size_t) c] * std::sin (0.05f * (float) s + (float) c));
    p.processBlock (b, m);
}
static void run (DeskTwin& p, const std::vector<float>& levels, int ticks) { for (int k = 0; k < ticks; ++k) { feed (p, levels); p.tickForTest(); } }
static const DeskTwin::Strip& chan (DeskTwin& p, int ch) { return p.getMixer()[(size_t) ch - 1]; }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;

    // Signal-flow verdicts.
    auto judgeAt = [] (float p3, float rms = -30.0f, float dc = 0.0f, float hum = 0.0f)
    { DeskTwin::Strip s; s.connected = true; s.peak3 = p3; s.rms3 = rms; s.dc = dc; s.hum = hum; s.humHz = 60; return DeskTwin::judge (s); };
    if (judgeAt (-80).level != 2 || judgeAt (-80).node != 3 || ! judgeAt (-80).title.startsWith ("No signal")) return fail ("no signal");
    if (judgeAt (0.2f).level != 2 || judgeAt (0.2f).node != 4 || ! judgeAt (0.2f).title.startsWith ("Clipping")) return fail ("clip");
    if (judgeAt (-45).level != 1 || judgeAt (-12).level != 0 || judgeAt (-3).level != 1) return fail ("levels");
    if (judgeAt (-20, -40, 0, 0.8f).node != 0 || judgeAt (-20, -20, 0.05f).title != "DC offset") return fail ("hum / dc");
    if (DeskTwin::judge (DeskTwin::Strip {}).level != 0) return fail ("no verdict without an input");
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
        DeskTwin::Strip dead; dead.peak3 = -90.0f; dead.connected = true;
        const auto adv = DeskTwin::patchAdvice (DeskTwin::judge (dead), p5);
        if (! adv.contains ("Row 9, jack 2") || ! adv.contains ("interface input 40") || ! adv.contains ("bottom jack")) return fail ("patch advice");
        DeskTwin::Strip fine; fine.peak3 = -12.0f; fine.connected = true;
        if (DeskTwin::patchAdvice (DeskTwin::judge (fine), p5).isNotEmpty()) return fail ("no advice when fine");
        DeskTwin::PatchPoint direct; direct.input = 4;
        if (! DeskTwin::patchAdvice (DeskTwin::judge (dead), direct).contains ("straight to interface input 4")) return fail ("no-bay advice");
    }

    {   // Virtual patch bay geometry and cables.
        DeskTwin::Patch pm; pm.mode = DeskTwin::normalled; pm.perRow = 24; pm.firstRow = 2; pm.firstInput = 1;
        if (PatchBayPage::outJack (pm, 26) != juce::Point<int> (1, 1) || PatchBayPage::inJack (pm, 26) != juce::Point<int> (1, 1)) return fail ("bay jack positions");
        if (PatchBayPage::parseJack ("Row 3, jack 2", pm) != juce::Point<int> (1, 1) || PatchBayPage::parseJack ("tie line", pm).x != -1) return fail ("bay jack parse");
        if (PatchBayPage::needsCable (pm, 5)) return fail ("normalled channel needs no cable");
        pm.edits[5] = { 9, {}, -1 };
        if (! PatchBayPage::needsCable (pm, 5)) return fail ("re-patched channel draws a cable");
        pm.edits[6] = { 0, {}, DeskTwin::notNormalled };
        if (! PatchBayPage::needsCable (pm, 6)) return fail ("not-normalled channel draws a cable");
        pm.mode = DeskTwin::noBay;
        if (PatchBayPage::needsCable (pm, 5)) return fail ("no bay, no cables");
    }
    {   // Outboard gear: catalog, chains saved in the patch text, advice names the chain.
        std::set<juce::String> ids;
        for (auto& m : gearCatalog()) if (! ids.insert (m.id).second || juce::String (m.model).isEmpty()) return fail ("gear catalog ids unique");
        if (gearCatalog().size() < 60 || ! gearIsPreamp ("neve1073spx") || gearIsPreamp ("ua1176")) return fail ("gear catalog types");
        DeskTwin::Patch pm; pm.mode = DeskTwin::normalled;
        pm.edits[3].gear = { "neve1073spx", "ua1176", "custom:Fairchild 670" };
        pm.edits[4].jack = {}; pm.edits[4].gear = { "la2a" };
        const auto back = DeskTwin::Patch::fromText (pm.toText());
        if (DeskTwin::patchFor (back, 3).gear != pm.edits[3].gear || DeskTwin::patchFor (back, 4).gear[0] != "la2a") return fail ("gear chain round trip");
        if (! PatchBayPage::needsCable (back, 3) || PatchBayPage::needsCable (back, 5)) return fail ("gear chain is cabled");
        DeskTwin::Strip dead; dead.connected = true; dead.peak3 = -90.0f;
        const auto adv = DeskTwin::patchAdvice (DeskTwin::judge (dead), DeskTwin::patchFor (back, 3));
        if (! adv.contains ("1176LN > Fairchild 670 > interface input 3") || adv.contains ("1073")) return fail ("gear advice names the chain");
        DeskTwin::Strip low; low.connected = true; low.peak3 = -50.0f;
        if (! DeskTwin::patchAdvice (DeskTwin::judge (low), DeskTwin::patchFor (back, 3)).contains ("1073SPX")) return fail ("front-end preamp advice");
    }

    {   // One copy meters every channel of a wide track; channels appear when signal arrives (mid-session too).
        DeskTwin t;
        if (! t.setBusesLayout ({ { juce::AudioChannelSet::discreteChannels (16) }, { juce::AudioChannelSet::discreteChannels (16) } })) return fail ("16-channel track accepted");
        t.setSource (DeskTwin::trackSource);
        t.setDesk ("Test desk", 24);
        std::vector<float> lv (16, 0.0f); lv[0] = 0.5f; lv[1] = 1.2f; lv[2] = 0.003f;
        run (t, lv, 30);
        if (t.getNumInputs() != 16 || t.getMixer().size() != 24) return fail ("one strip per console channel");
        if (! chan (t, 1).connected || chan (t, 17).connected) return fail ("inputs beyond the track are 'no input'");
        if (std::abs (chan (t, 1).peak3 - DeskTwin::toDb (0.5f)) > 0.5f) return fail ("channel 1 level");
        if (! chan (t, 2).clip || DeskTwin::judge (chan (t, 2)).title.startsWith ("Clipping") == false) return fail ("channel 2 clipping");
        if (! chan (t, 1).inUse || ! chan (t, 3).inUse || chan (t, 5).inUse) return fail ("in use = had signal");
        lv[4] = 0.4f; run (t, lv, 5);                                // a source added mid-session
        if (! chan (t, 5).inUse) return fail ("channel added mid-session appears");
        t.setChannelName (9, "Lead Vox");
        if (! chan (t, 9).inUse || DeskTwin::judge (chan (t, 9)).level != 2) return fail ("named silent channel is checked");
        DeskTwin::Patch pm; pm.mode = DeskTwin::normalled; pm.edits[1] = { 5, {}, -1 }; t.setPatch (pm);
        run (t, lv, 2);
        if (chan (t, 1).input != 5 || std::abs (chan (t, 1).peak - DeskTwin::toDb (0.4f)) > 0.5f) return fail ("patch map routes input 5 to channel 1");

        juce::MemoryBlock mb; t.getStateInformation (mb);
        DeskTwin u; u.setStateInformation (mb.getData(), (int) mb.getSize());
        if (u.getSource() != DeskTwin::trackSource || u.getDesk().ch != 24 || u.getDesk().name != "Test desk") return fail ("state: source and console");
        if (u.getChannelName (9) != "Lead Vox" || DeskTwin::patchFor (u.getPatch(), 1).input != 5) return fail ("state: names and patch");
    }
    {   // Setup check finds patching mistakes and proposes fixes from the user's setup.
        DeskTwin t;
        t.setBusesLayout ({ { juce::AudioChannelSet::discreteChannels (8) }, { juce::AudioChannelSet::discreteChannels (8) } });
        t.setSource (DeskTwin::trackSource);
        t.setDesk ("Test desk", 12);
        t.setChannelName (2, "Snare"); t.setChannelName (3, "Hat"); t.setChannelName (10, "Vox");
        DeskTwin::Patch pm; pm.mode = DeskTwin::normalled;
        pm.edits[3] = { 2, {}, -1 };                       // Hat patched into input 2 too
        pm.edits[5].gear = { "ua1176" }; pm.edits[6].gear = { "ua1176" };
        t.setPatch (pm);
        std::vector<float> lv (8, 0.0f); lv[0] = 0.3f; lv[6] = 0.4f;   // input 7 live, but ch 7 maps to it... make ch 7 map elsewhere
        auto pm2 = pm; pm2.edits[7] = { 8, {}, -1 }; t.setPatch (pm2);  // ch 7 -> input 8, so input 7 is orphaned
        t.setChannelName (7, "Gtr");
        run (t, lv, 40);
        const auto is = t.checkSetup();
        auto has = [&] (const char* text) { for (auto& i : is) if (i.title.contains (text) || i.fix.contains (text)) return true; return false; };
        if (! has ("Patching Ch 3 Hat into input 2 breaks Ch 2 Snare's normal")) return fail ("setup: re-patch steals a used channel's input");
        {
            auto pm3 = t.getPatch(); pm3.edits[2] = { 2, {}, -1 }; t.setPatch (pm3);   // now two cables into input 2
            run (t, lv, 2);
            bool two = false; for (auto& i : t.checkSetup()) two |= i.title.contains ("Ch 2 Snare and Ch 3 Hat are all patched to interface input 2");
            if (! two) return fail ("setup: two cables into one input");
        }
        if (! has ("Ch 10 Vox is patched to input 10, but the interface has 8 inputs")) return fail ("setup: input past the interface");
        if (! has ("12 channels and the interface 8 inputs")) return fail ("setup: console bigger than interface");
        if (! has ("Ch 7 Gtr is silent, but input 7 has signal")) return fail ("setup: wrong-jack guess");
        if (! has ("1176LN is on Ch 5 and Ch 6")) return fail ("setup: one unit on two channels");
        if (is.front().level != 2) return fail ("setup: problems first");
    }
    {   // In use without names: signal history, desk hiss, and what's set up on the bay.
        DeskTwin t;
        t.setBusesLayout ({ { juce::AudioChannelSet::discreteChannels (8) }, { juce::AudioChannelSet::discreteChannels (8) } });
        t.setSource (DeskTwin::trackSource);
        t.setDesk ("Test desk", 8);
        std::vector<float> lv (8, 0.0f); lv[1] = 0.4f; lv[2] = 0.0001f; lv[5] = 0.3f;   // ch 2 playing, ch 3 only hiss, ch 6 playing
        run (t, lv, 40);
        if (! chan (t, 2).inUse || ! chan (t, 3).inUse || chan (t, 5).inUse) return fail ("in use from signal and hiss");
        if (! chan (t, 3).hiss || DeskTwin::judge (chan (t, 3)).title != "Only desk hiss, no source") return fail ("hiss = live path, no source");
        { DeskTwin::Patch pm; pm.edits[4].gear = { "la2a" }; t.setPatch (pm); }
        if (! chan (t, 4).inUse) return fail ("in use when set up with gear");
        lv[1] = 0.0f; run (t, lv, 70);                                        // ch 2 drops out
        if (! chan (t, 2).inUse || ! DeskTwin::judge (chan (t, 2)).title.contains ("had signal earlier")) return fail ("drop-out keeps the channel in use");

        // Re-patching ch 7 onto input 6 cuts off ch 6, which had signal: flagged with no names at all.
        auto pm = t.getPatch(); pm.mode = DeskTwin::normalled; pm.edits[7] = { 6, {}, -1 }; t.setPatch (pm);
        run (t, lv, 2);
        bool cut = false; for (auto& i : t.checkSetup()) cut |= i.title.contains ("Patching Ch 7 into input 6 breaks Ch 6's normal");
        if (! cut) return fail ("unnamed channel losing its normal");

        // Wrong jack without names: ch 1 plays, then goes quiet as input 8 comes alive.
        DeskTwin w;
        w.setBusesLayout ({ { juce::AudioChannelSet::discreteChannels (8) }, { juce::AudioChannelSet::discreteChannels (8) } });
        w.setSource (DeskTwin::trackSource);
        w.setDesk ("Test desk", 8);
        std::vector<float> a (8, 0.0f); a[0] = 0.3f; a[3] = 0.3f;              // ch 1 and ch 4 playing
        run (w, a, 40);
        w.advanceClockForTest (120000); run (w, a, 5);                        // two minutes later, still playing
        a[0] = 0.0f; a[7] = 0.3f; run (w, a, 70);                             // cable moved from input 1 to input 8
        bool wrong = false, falseAlarm = false;
        for (auto& i : w.checkSetup()) { wrong |= i.title.startsWith ("Ch 1 went quiet just as input 8 came alive"); falseAlarm |= i.title.contains ("input 4"); }
        if (! wrong || falseAlarm) return fail ("wrong jack from timing, no names");
    }
    {   // Interface mode without a host sample rate yet: no crash, a status line.
        DeskTwin t; t.tickForTest();
        if (t.getInputStatus().isEmpty() || t.getSource() != DeskTwin::interfaceSource) return fail ("interface status");
    }

    // A session for the screenshots: 16 inputs on a 16-channel console.
    DeskTwin me;
    me.setBusesLayout ({ { juce::AudioChannelSet::discreteChannels (32) }, { juce::AudioChannelSet::discreteChannels (32) } });
    me.setSource (DeskTwin::trackSource);
    me.setDesk ("Audient ASP8024-HE", 32);
    const std::vector<std::pair<const char*, float>> tracks { { "Kick In", 0.4f }, { "Kick Out", 0.3f }, { "Snare Top", 0.6f }, { "Snare Btm", 0.0f },
                                                              { "Hat", 0.15f }, { "Toms", 0.35f }, { "OH L", 0.5f }, { "OH R", 0.48f },
                                                              { "Bass DI", 1.3f }, { "Gtr 1", 0.006f }, { "Lead Vox", 0.7f }, { "", 0.2f },
                                                              { "", 0.0f }, { "", 0.0f }, { "", 0.0f }, { "", 0.0f } };
    std::vector<float> lv;
    for (size_t i = 0; i < tracks.size(); ++i) { lv.push_back (tracks[i].second); me.setChannelName ((int) i + 1, tracks[i].first); }
    lv.resize (32, 0.0f);
    lv[13] = lv[9]; lv[9] = 0.0f;      // Gtr 1's signal arrives at input 14 (its cable), input 10 is quiet
    lv[15] = lv[11]; lv[11] = 0.0f;    // ch 12 arrives at input 16
    me.setChannelName (13, "Keys"); lv[14] = 0.3f;   // Keys plugged into input 15 by mistake; input 13 silent
    {
        DeskTwin::Patch pm; pm.mode = DeskTwin::normalled; pm.perRow = 16; pm.firstRow = 1; pm.firstInput = 1;
        pm.edits[4] = { 0, {}, DeskTwin::notNormalled };   // Snare Btm: always patched
        pm.edits[10] = { 14, {}, -1 };                     // Gtr 1 re-patched into input 14
        pm.edits[12] = { 16, {}, -1 };                     // ch 12 re-patched into input 16
        pm.edits[11].gear = { "neve1073spx", "ua1176", "eqp1a" };   // Lead Vox: 1073 front end, 1176 > Pultec to the interface
        pm.edits[9].gear = { "la2a" };                               // Bass DI through an LA-2A
        me.setPatch (pm);
    }
    run (me, lv, 70);

    me.uiWidth = 1400; me.uiHeight = 860;   // screenshots at a bigger window size
    std::unique_ptr<juce::AudioProcessorEditor> ed (me.createEditor());
    auto* e = dynamic_cast<DeskTwinEditor*> (ed.get());
    if (e == nullptr || e->currentPage() != DeskTwinEditor::mixerPage) return fail ("opens on mixer when a console is set");
    auto show = [&] (DeskTwinEditor::Page pg) { e->showPage (pg); for (int k = 0; k < 4; ++k) { feed (me, lv); me.tickForTest(); pump (30); } };
    show (DeskTwinEditor::mixerPage);
    if (e->getStrips().data().size() != 32 || e->getStrips().inUseCount() < 12) return fail ("mixer shows every console channel");

    if (argc > 1)
    {
        const juce::String pre (argv[1]);
        save (*ed, pre + "-mixer.png");
        show (DeskTwinEditor::flowPage); save (*ed, pre + "-flow.png");
        show (DeskTwinEditor::patchPage); save (*ed, pre + "-patch.png");
        e->patchBayPage().showBay (false); show (DeskTwinEditor::patchPage); save (*ed, pre + "-patchlist.png"); e->patchBayPage().showBay (true);
        show (DeskTwinEditor::consolePage); save (*ed, pre + "-console.png");
        show (DeskTwinEditor::inputPage); save (*ed, pre + "-input.png");
    }
    std::puts ("plugin self-test passed");
    return 0;
}
