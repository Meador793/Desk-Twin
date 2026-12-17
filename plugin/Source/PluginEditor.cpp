#include "PluginEditor.h"
#include "Consoles.h"

namespace
{
    const juce::Colour ink (0xffeef0f3), dim (0xff9aa0aa), green (0xff3ddc6a), red (0xffff3b30), amberWarn (0xffe9c46a),
                       lcd (0xff0c1418), lcdText (0xff7ff7e0), amber (0xfff2a33a), grey (0xff5c6068);
    constexpr int W = 900, H = 500, cheek = 26;

    juce::Colour levelColour (int level) { return level == 2 ? red : level == 1 ? amberWarn : green; }

    void ledMeter (juce::Graphics& g, juce::Rectangle<float> m, float db, float holdDb, bool clipping, int segs, bool active = true)
    {
        g.setColour (juce::Colour (0xff0d0e11)); g.fillRoundedRectangle (m.expanded (3.0f), 4.0f);
        const auto col = DeskTwinEditor::meterColour (clipping);
        const float segH = m.getHeight() / (float) segs;
        const float lit = active ? juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f) * (float) segs : 0.0f;
        for (int i = 0; i < segs; ++i)
        {
            auto s = juce::Rectangle<float> (m.getX(), m.getBottom() - (float) (i + 1) * segH, m.getWidth(), segH).reduced (0.0f, 1.0f);
            const bool on = (float) i < lit;
            g.setColour (on ? col : col.withAlpha (active ? 0.12f : 0.05f));
            g.fillRoundedRectangle (s, 1.5f);
            if (on) { g.setColour (col.withAlpha (0.22f)); g.fillRoundedRectangle (s.expanded (2.0f, 0.5f), 2.0f); }
        }
        if (active && holdDb > -60.0f)
        {
            const float hy = m.getBottom() - juce::jlimit (0.0f, 1.0f, (holdDb + 60.0f) / 60.0f) * m.getHeight();
            g.setColour (juce::Colours::white.withAlpha (0.9f)); g.fillRect (m.getX(), hy - 1.0f, m.getWidth(), 2.0f);
        }
    }
}

// ---------- look ----------
DeskTwinLook::DeskTwinLook()
{
    setColour (juce::ComboBox::backgroundColourId, lcd);
    setColour (juce::ComboBox::textColourId, lcdText);
    setColour (juce::ComboBox::outlineColourId, lcdText.withAlpha (0.3f));
    setColour (juce::ComboBox::arrowColourId, lcdText);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1c1e23));
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, amber);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colour (0xff1d1204));
    setColour (juce::TextButton::textColourOffId, ink);
    setColour (juce::TextButton::textColourOnId, juce::Colour (0xff1d1204));
}

void DeskTwinLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&)
{
    const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float a = start + pos * (end - start);

    juce::Path track; track.addCentredArc (c.x, c.y, r, r, 0.0f, start, end, true);
    g.setColour (juce::Colour (0xff1a1c22)); g.strokePath (track, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path val; val.addCentredArc (c.x, c.y, r, r, 0.0f, start, a, true);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff27e1c1), c.x - r, c.y + r, juce::Colour (0xffb06cff), c.x + r, c.y - r, false));
    g.strokePath (val, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float kr = r - 9.0f;
    g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillEllipse (c.x - kr + 2, c.y - kr + 4, kr * 2, kr * 2);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd9dde3), c.x - kr, c.y - kr, juce::Colour (0xff5d626b), c.x + kr, c.y + kr, false));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
    g.setColour (juce::Colour (0x55000000));
    for (int i = 0; i < 48; ++i)
    {
        const float t = juce::MathConstants<float>::twoPi * (float) i / 48.0f;
        g.drawLine (c.x + std::cos (t) * (kr - 4), c.y + std::sin (t) * (kr - 4), c.x + std::cos (t) * kr, c.y + std::sin (t) * kr, 1.0f);
    }
    const float cr = kr - 6.0f;
    juce::ColourGradient cap (juce::Colour (0xfff7f8fa), c.x - cr * 0.4f, c.y - cr * 0.6f, juce::Colour (0xff8a9099), c.x + cr * 0.6f, c.y + cr, true);
    cap.addColour (0.45, juce::Colour (0xffc9cdd4));
    g.setGradientFill (cap); g.fillEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2);
    g.setColour (juce::Colour (0x22000000));
    for (float rr = cr * 0.25f; rr < cr; rr += 2.5f) g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 0.6f);

    juce::Path ptr; ptr.addRoundedRectangle (-1.8f, -cr + 3.0f, 3.6f, cr * 0.55f, 1.5f);
    g.setColour (juce::Colour (0xff1b1d22));
    g.fillPath (ptr, juce::AffineTransform::rotation (a).translated (c.x, c.y));
}

juce::Label* DeskTwinLook::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setColour (juce::Label::textColourId, ink);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setFont (juce::FontOptions (15.0f, juce::Font::bold));
    return l;
}

void DeskTwinLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    g.setGradientFill (juce::ColourGradient (on ? juce::Colour (0xffffd27a) : juce::Colour (0xff4a4f58), r.getX(), r.getY(),
                                             on ? amber : juce::Colour (0xff2a2d34), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (over ? juce::Colours::white.withAlpha (0.35f) : juce::Colours::black.withAlpha (0.5f));
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
}

// ---------- mixer page ----------
void MixerStrips::setData (const std::vector<DeskTwin::Strip>& mix, int deskChannels)
{
    int n = deskChannels;
    for (auto& s : mix) n = juce::jmax (n, s.ch);
    strips.assign ((size_t) n, DeskTwin::Strip());
    linked = 0;
    const auto now = juce::Time::getMillisecondCounter();
    for (auto& s : mix)
    {
        if (s.ch < 1 || s.ch > n) continue;
        strips[(size_t) s.ch - 1] = s; ++linked;
        if (s.clip || s.peak > -0.5f) clipAt[s.ch] = now;
        auto& h = hold[s.ch];
        if (s.peak >= h.first || now - h.second > 1500) h = { s.peak, now };
    }
    for (int i = 0; i < n; ++i) if (strips[(size_t) i].ch == 0) strips[(size_t) i].ch = -(i + 1); // negative = no DeskTwin on it
    setSize (juce::jmax (getParentWidth(), n * stripW + 8), getHeight());
    repaint();
}

void MixerStrips::paint (juce::Graphics& g)
{
    if (strips.empty())
    {
        g.setColour (dim); g.setFont (juce::FontOptions (15.0f));
        g.drawFittedText ("Choose your console on the CONSOLE page,\nthen insert DeskTwin on each track you record from the desk.",
                          getLocalBounds().reduced (20), juce::Justification::centred, 4);
        return;
    }
    const auto now = juce::Time::getMillisecondCounter();
    for (size_t i = 0; i < strips.size(); ++i)
    {
        const auto& s = strips[i];
        const bool active = s.ch > 0;
        const int ch = active ? s.ch : -s.ch;
        auto r = juce::Rectangle<float> ((float) i * stripW + 4.0f, 2.0f, (float) stripW - 6.0f, (float) getHeight() - 4.0f);

        g.setGradientFill (juce::ColourGradient (juce::Colour (active ? 0xff30343c : 0xff23262c), r.getX(), r.getY(), juce::Colour (0xff1d1f24), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 6.0f);
        if (s.mine)
        {
            g.setColour (amber.withAlpha (0.3f)); g.drawRoundedRectangle (r.expanded (1.5f), 7.0f, 3.0f);
            g.setColour (amber); g.drawRoundedRectangle (r, 6.0f, 1.5f);
        }
        else { g.setColour (juce::Colour (0x55000000)); g.drawRoundedRectangle (r, 6.0f, 1.0f); }

        auto in = r.reduced (5.0f, 6.0f);
        auto badge = in.removeFromTop (20.0f);
        g.setColour (s.mine ? amber : juce::Colour (active ? 0xff4a4f58 : 0xff33363d)); g.fillRoundedRectangle (badge, 4.0f);
        g.setColour (s.mine ? juce::Colour (0xff1d1204) : active ? ink : dim); g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (juce::String (ch), badge, juce::Justification::centred);

        in.removeFromTop (5.0f);
        const bool clipping = active && now - (clipAt.count (ch) ? clipAt.at (ch) : 0u) < 1500;
        auto lamp = in.removeFromTop (7.0f).reduced (6.0f, 0.0f);
        g.setColour (clipping ? red : red.withAlpha (active ? 0.15f : 0.06f)); g.fillRoundedRectangle (lamp, 2.5f);

        auto name = in.removeFromBottom (40.0f);
        g.setColour (lcd); g.fillRoundedRectangle (name, 4.0f);
        g.setColour (active && s.name.isNotEmpty() ? lcdText : lcdText.withAlpha (0.35f));
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::bold));
        g.drawFittedText (! active ? "NO PLUGIN" : s.name.isEmpty() ? "NO NAME" : s.name.toUpperCase(), name.reduced (3.0f).toNearestInt(), juce::Justification::centred, 3, 0.8f);

        auto pk = in.removeFromBottom (16.0f);
        const float h = active && hold.count (ch) ? hold.at (ch).first : -120.0f;
        g.setColour (clipping ? red : dim); g.setFont (juce::FontOptions (11.0f));
        g.drawText (! active ? juce::String() : h > -60.0f ? juce::String (h, 1) : juce::String ("-inf"), pk, juce::Justification::centred);
        in.removeFromTop (6.0f); in.removeFromBottom (4.0f);
        ledMeter (g, in.withSizeKeepingCentre (16.0f, in.getHeight()), s.peak, h, clipping, 30, active);
    }
}

// ---------- signal-flow page ----------
void FlowView::setData (const std::vector<DeskTwin::Strip>& mix, const juce::String& deskName)
{
    strips = mix;
    std::stable_sort (strips.begin(), strips.end(), [] (const DeskTwin::Strip& a, const DeskTwin::Strip& b)
                      { return DeskTwin::judge (a).level > DeskTwin::judge (b).level; });
    desk = deskName;
    setSize (getParentWidth(), mapH + juce::jmax (1, (int) strips.size()) * laneH + 10);
    repaint();
}

void FlowView::paint (juce::Graphics& g)
{
    // Whole setup, left to right.
    int worst[5] = { -1, -1, -1, -1, -1 }, count[5] = {};
    for (auto& s : strips)
    {
        const auto v = DeskTwin::judge (s);
        for (int k = 0; k < 5; ++k) worst[k] = juce::jmax (worst[k], 0);
        if (v.node >= 0) { worst[v.node] = juce::jmax (worst[v.node], v.level); if (v.level > 0) ++count[v.node]; }
    }
    const juce::String titles[5] { "SOURCES", "CONSOLE", "ROUTING", "INTERFACE", "DAW" };
    const juce::String names[5] { "Mics & instruments", desk.isNotEmpty() ? desk : juce::String ("Your console"), "Buses & direct outs", "Audio interface", "Tracks with DeskTwin" };
    const int nodeOfBlock[5] { 0, 1, 2, 3, 4 };
    const float bw = ((float) getWidth() - 4 * 26.0f) / 5.0f;
    for (int k = 0; k < 5; ++k)
    {
        auto r = juce::Rectangle<float> ((float) k * (bw + 26.0f), 8.0f, bw, (float) mapH - 30.0f);
        const int lv = worst[nodeOfBlock[k]];
        const auto col = lv < 0 ? grey : levelColour (lv);
        g.setColour (col.withAlpha (0.15f)); g.fillRoundedRectangle (r.expanded (3.0f), 11.0f);
        g.setColour (juce::Colour (0xff2a2d34)); g.fillRoundedRectangle (r, 9.0f);
        g.setColour (col); g.drawRoundedRectangle (r, 9.0f, 2.0f);
        auto t = r.reduced (10.0f, 8.0f);
        g.setColour (dim); g.setFont (juce::FontOptions (11.0f)); g.drawText (titles[k], t.removeFromTop (14.0f), juce::Justification::left);
        g.setColour (ink); g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
        g.drawFittedText (names[k], t.removeFromTop (40.0f).toNearestInt(), juce::Justification::topLeft, 2);
        g.setColour (col); g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        const int c = count[nodeOfBlock[k]];
        g.drawText (lv < 0 ? juce::String ("Not checked") : c > 0 ? (lv == 2 ? juce::String (c) + (c > 1 ? " problems" : " problem") : juce::String (c) + " to check") : juce::String ("All good"),
                    t.removeFromBottom (18.0f), juce::Justification::left);
        if (k < 4)
        {
            const float y = r.getCentreY(), x = r.getRight() + 4.0f;
            g.setColour (dim); g.drawLine (x, y, x + 16.0f, y, 2.0f);
            juce::Path a; a.addTriangle (x + 18.0f, y, x + 12.0f, y - 5.0f, x + 12.0f, y + 5.0f); g.fillPath (a);
        }
    }

    // Legend.
    auto lg = juce::Rectangle<float> (0.0f, (float) mapH - 18.0f, (float) getWidth(), 14.0f);
    g.setFont (juce::FontOptions (12.0f));
    for (auto [c, t] : { std::pair { green, "Signal OK" }, { amberWarn, "Worth checking" }, { red, "Signal stops or breaks here" }, { grey, "No data" } })
    {
        g.setColour (c); g.fillRoundedRectangle (lg.removeFromLeft (12.0f).withSizeKeepingCentre (12.0f, 12.0f), 3.0f);
        g.setColour (dim); g.drawText (t, lg.removeFromLeft (180.0f).withTrimmedLeft (6.0f), juce::Justification::left);
    }

    if (strips.empty())
    {
        g.setColour (dim); g.setFont (juce::FontOptions (14.0f));
        g.drawFittedText ("Insert DeskTwin on the tracks you record from the desk and play some signal. Each track gets a lane here, live, with problems listed first.",
                          juce::Rectangle<int> (0, mapH, getWidth(), laneH).reduced (10), juce::Justification::centredLeft, 3);
        return;
    }

    // One lane per linked track.
    const auto& nodes = DeskTwin::flowNodes();
    float y = (float) mapH;
    for (auto& s : strips)
    {
        const auto v = DeskTwin::judge (s);
        const bool dead = v.level == 2 && v.title.startsWith ("No signal");
        auto lane = juce::Rectangle<float> (0.0f, y, (float) getWidth(), (float) laneH - 8.0f);
        y += (float) laneH;
        g.setColour (juce::Colour (0xff2a2d34)); g.fillRoundedRectangle (lane, 8.0f);
        g.setColour (levelColour (v.level)); g.fillRoundedRectangle (lane.withWidth (5.0f), 2.0f);
        auto in = lane.reduced (14.0f, 7.0f);
        auto head = in.removeFromTop (18.0f);
        g.setColour (ink); g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
        g.drawText ("Ch " + juce::String (s.ch) + "  " + (s.name.isNotEmpty() ? s.name : juce::String ("(no name)")), head, juce::Justification::left);
        g.setColour (levelColour (v.level)); g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (v.level == 2 ? (dead ? "SIGNAL STOPS" : "PROBLEM") : v.level == 1 ? "WORTH CHECKING" : "SIGNAL OK END TO END", head, juce::Justification::right);
        in.removeFromTop (4.0f);

        auto chain = in.removeFromTop (26.0f);
        const float nw = (chain.getWidth() - 4 * 18.0f) / 5.0f;
        for (int k = 0; k < 5; ++k)
        {
            const bool past = dead && k > v.node;
            const auto col = past ? grey : k == v.node ? levelColour (v.level) : v.level == 2 && dead && k < v.node ? amberWarn : green;
            auto n = juce::Rectangle<float> (chain.getX() + (float) k * (nw + 18.0f), chain.getY(), nw, chain.getHeight());
            if (k == v.node && v.level > 0) { g.setColour (col.withAlpha (0.25f)); g.fillRoundedRectangle (n.expanded (3.0f), 7.0f); }
            g.setColour (juce::Colour (0xff1d1f24)); g.fillRoundedRectangle (n, 6.0f);
            g.setColour (col); g.drawRoundedRectangle (n, 6.0f, 1.8f);
            g.setColour (ink); g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
            g.drawText (k == 4 ? (s.name.isNotEmpty() ? s.name : nodes[k]) : nodes[k], n.reduced (6.0f, 0.0f), juce::Justification::centredLeft, true);
            if (k < 4) { g.setColour (past || (dead && k >= v.node) ? grey : col); g.fillRect (n.getRight(), n.getCentreY() - 1.5f, 18.0f, 3.0f); }
        }
        in.removeFromTop (5.0f);
        g.setFont (juce::FontOptions (12.5f));
        if (v.level > 0)
        {
            g.setColour (v.level == 2 ? juce::Colour (0xffffc9ca) : juce::Colour (0xfff5dc8e));
            g.drawFittedText ((dead ? "Signal stops at " : "At ") + nodes[v.node].toLowerCase() + ": " + v.title + ". " + v.hint,
                              in.toNearestInt(), juce::Justification::topLeft, 2, 0.9f);
        }
        else
        {
            g.setColour (dim);
            g.drawText ("Peak " + juce::String (s.peak3, 1) + " dBFS over the last 3 seconds. Signal reaches this track cleanly.", in, juce::Justification::topLeft);
        }
    }
}

// ---------- editor ----------
juce::Colour DeskTwinEditor::meterColour (bool clipping) { return clipping ? red : green; }

DeskTwinEditor::DeskTwinEditor (DeskTwin& p)
    : AudioProcessorEditor (p), proc (p), attach (*p.deskChannel, channel)
{
    setLookAndFeel (&look);
    for (int i = 0; i < 4; ++i)
    {
        tabs[i].setClickingTogglesState (false);
        tabs[i].onClick = [this, i] { showPage ((Page) i); };
        addAndMakeVisible (tabs[i]);
    }

    mixView.setViewedComponent (&strips, false);
    mixView.setScrollBarsShown (false, true);
    mixView.setScrollBarThickness (8);
    addChildComponent (mixView);
    flowViewport.setViewedComponent (&flow, false);
    flowViewport.setScrollBarsShown (true, false);
    flowViewport.setScrollBarThickness (8);
    addChildComponent (flowViewport);

    channel.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    channel.textFromValueFunction = [] (double v) { return v < 0.5 ? juce::String ("Auto") : "Ch " + juce::String ((int) v); };
    channel.valueFromTextFunction = [] (const juce::String& t) { return (double) t.retainCharacters ("0123456789").getIntValue(); };
    channel.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 22);
    addChildComponent (channel);

    // For hosts that don't pass track names to plug-ins (e.g. Studio One).
    manualName.setTextToShowWhenEmpty ("Type the track name here", dim);
    manualName.setText (p.getManualName(), false);
    manualName.setFont (juce::FontOptions (15.0f));
    manualName.setColour (juce::TextEditor::backgroundColourId, lcd);
    manualName.setColour (juce::TextEditor::textColourId, lcdText);
    manualName.setColour (juce::TextEditor::outlineColourId, lcdText.withAlpha (0.3f));
    manualName.onTextChange = [this] { proc.setManualName (manualName.getText()); };
    addChildComponent (manualName);

    // Console picker.
    juce::StringArray makers;
    for (auto& c : consoleModels()) makers.addIfNotAlreadyThere (c.maker);
    maker.addItemList (makers, 1);
    maker.onChange = [this] { fillModels(); };
    model.onChange = [this] { fillSizes(); };
    customCh.setRange (1, 128, 1);
    customCh.setValue (proc.getDesk().isSet() ? proc.getDesk().ch : 24, juce::dontSendNotification);
    customCh.setColour (juce::Slider::textBoxTextColourId, ink);
    useConsole.onClick = [this]
    {
        const int mi = model.getSelectedItemIndex(), si = size.getSelectedItemIndex();
        if (mi < 0 || si < 0) return;
        const auto& c = consoleModels()[(size_t) modelIndex[(size_t) mi]];
        proc.setDesk (juce::String (c.maker) + " " + c.model, c.sizes[(size_t) si]);
        showPage (mixerPage);
    };
    useCustom.onClick = [this] { proc.setDesk ("Custom console", (int) customCh.getValue()); showPage (mixerPage); };
    for (juce::Component* c : { (juce::Component*) &maker, (juce::Component*) &model, (juce::Component*) &size, (juce::Component*) &customCh,
                                (juce::Component*) &useConsole, (juce::Component*) &useCustom })
        addChildComponent (c);
    // Start the picker on the current console, if it's one of the models.
    maker.setSelectedItemIndex (0);
    for (auto& c : consoleModels())
        if (p.getDesk().name == juce::String (c.maker) + " " + c.model)
        {
            maker.setText (c.maker);
            model.setText (c.model);
            const auto it = std::find (c.sizes.begin(), c.sizes.end(), p.getDesk().ch);
            if (it != c.sizes.end()) size.setSelectedItemIndex ((int) (it - c.sizes.begin()), juce::dontSendNotification);
            break;
        }

    setSize (W, H);
    showPage (proc.getDesk().isSet() ? mixerPage : consolePage); // first use: choose the console
    startTimerHz (30);
}

DeskTwinEditor::~DeskTwinEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void DeskTwinEditor::fillModels()
{
    model.clear (juce::dontSendNotification);
    modelIndex.clear();
    const auto mk = maker.getText();
    for (size_t i = 0; i < consoleModels().size(); ++i)
        if (mk == consoleModels()[i].maker) { modelIndex.push_back ((int) i); model.addItem (consoleModels()[i].model, (int) modelIndex.size()); }
    model.setSelectedItemIndex (0);
}

void DeskTwinEditor::fillSizes()
{
    size.clear (juce::dontSendNotification);
    const int mi = model.getSelectedItemIndex();
    if (mi < 0) return;
    int id = 1;
    for (int n : consoleModels()[(size_t) modelIndex[(size_t) mi]].sizes) size.addItem (juce::String (n) + " channels", id++);
    size.setSelectedItemIndex (0, juce::dontSendNotification);
}

void DeskTwinEditor::showPage (Page p)
{
    page = p;
    for (int i = 0; i < 4; ++i) tabs[i].setToggleState (i == (int) p, juce::dontSendNotification);
    mixView.setVisible (p == mixerPage);
    flowViewport.setVisible (p == flowPage);
    channel.setVisible (p == trackPage);
    manualName.setVisible (p == trackPage && ! proc.hostSendsName());
    for (juce::Component* c : { (juce::Component*) &maker, (juce::Component*) &model, (juce::Component*) &size, (juce::Component*) &customCh,
                                (juce::Component*) &useConsole, (juce::Component*) &useCustom })
        c->setVisible (p == consolePage);
    timerCallback();
}

void DeskTwinEditor::timerCallback()
{
    const auto now = juce::Time::getMillisecondCounter();
    const float pk = proc.getLastPeakDb();
    shown = juce::jmax (pk, shown - 1.2f);
    if (pk >= hold || now - holdAt > 1500) { hold = pk; holdAt = now; }
    if (pk > -0.5f) clipAt = now;
    hue = std::fmod (hue + 0.002f, 1.0f);
    if (page == mixerPage) strips.setData (proc.getMixer(), proc.getDesk().ch);
    if (page == flowPage) flow.setData (proc.getMixer(), proc.getDesk().name);
    if (page == trackPage) manualName.setVisible (! proc.hostSendsName());
    repaint();
}

juce::Rectangle<float> DeskTwinEditor::faceArea() const
{
    return getLocalBounds().toFloat().reduced ((float) cheek, 0.0f).reduced (4.0f, 6.0f);
}

void DeskTwinEditor::paintWood (juce::Graphics& g, juce::Rectangle<float> r, int seed) const
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff7a4a26), r.getX(), r.getY(), juce::Colour (0xff3e2210), r.getRight(), r.getBottom(), false));
    g.fillRect (r);
    juce::Random rnd (seed);
    for (int i = 0; i < 30; ++i)
    {
        juce::Path grain;
        const float x0 = r.getX() + rnd.nextFloat() * r.getWidth(), amp = 1.0f + rnd.nextFloat() * 2.5f, ph = rnd.nextFloat() * 6.0f;
        grain.startNewSubPath (x0, r.getY());
        for (float yy = r.getY(); yy <= r.getBottom(); yy += 6.0f) grain.lineTo (x0 + amp * std::sin (yy * 0.05f + ph), yy);
        g.setColour (juce::Colour (rnd.nextBool() ? 0x33000000u : 0x22ffd9a0u));
        g.strokePath (grain, juce::PathStrokeType (0.5f + rnd.nextFloat()));
    }
    g.setGradientFill (juce::ColourGradient (juce::Colour (0x44ffffff), r.getX(), r.getY(), juce::Colour (0x00ffffff), r.getX() + r.getWidth() * 0.6f, r.getY(), false));
    g.fillRect (r);
}

void DeskTwinEditor::paint (juce::Graphics& g)
{
    const auto all = getLocalBounds().toFloat();
    paintWood (g, all.withWidth ((float) cheek), 7);
    paintWood (g, all.withLeft (all.getRight() - cheek), 11);

    auto face = faceArea();
    const auto c1 = juce::Colour::fromHSV (hue, 0.75f, 1.0f, 1.0f), c2 = juce::Colour::fromHSV (std::fmod (hue + 0.35f, 1.0f), 0.75f, 1.0f, 1.0f);
    for (int i = 6; i >= 1; --i)
    {
        g.setGradientFill (juce::ColourGradient (c1.withAlpha (0.06f * (float) i), face.getX(), face.getY(), c2.withAlpha (0.06f * (float) i), face.getRight(), face.getBottom(), false));
        g.drawRoundedRectangle (face.expanded ((float) i), 9.0f, 2.0f);
    }
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3e46), face.getX(), face.getY(), juce::Colour (0xff1c1e23), face.getX(), face.getBottom(), false));
    g.fillRoundedRectangle (face, 8.0f);
    juce::Random rnd (3);
    for (float yy = face.getY() + 2; yy < face.getBottom() - 2; yy += 1.5f)
    {
        g.setColour (juce::Colour (rnd.nextBool() ? 0x0affffffu : 0x0a000000u));
        g.drawHorizontalLine ((int) yy, face.getX() + 3, face.getRight() - 3);
    }
    g.setGradientFill (juce::ColourGradient (c1.withAlpha (0.9f), face.getX(), 0, c2.withAlpha (0.9f), face.getRight(), 0, false));
    g.drawRoundedRectangle (face, 8.0f, 1.2f);
    for (auto pt : { face.getTopLeft() + juce::Point<float> (10, 10), face.getTopRight() + juce::Point<float> (-10, 10),
                     face.getBottomLeft() + juce::Point<float> (10, -10), face.getBottomRight() + juce::Point<float> (-10, -10) })
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe3e6ea), pt.x - 3, pt.y - 3, juce::Colour (0xff6c727b), pt.x + 3, pt.y + 3, false));
        g.fillEllipse (pt.x - 4, pt.y - 4, 8, 8);
        g.setColour (juce::Colour (0x99000000)); g.drawLine (pt.x - 2.5f, pt.y + 1, pt.x + 2.5f, pt.y - 1, 1.0f);
    }

    auto inner = face.reduced (22.0f, 14.0f);
    auto title = inner.removeFromTop (30.0f);
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.setColour (juce::Colour (0x88000000)); g.drawText ("DeskTwin", title.translated (0, 1), juce::Justification::centredLeft);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffd27a), title.getX(), 0, amber, title.getX() + 120, 0, false));
    g.drawText ("DeskTwin", title, juce::Justification::centredLeft);

    // Link lamp: how many DeskTwin copies are sharing this console.
    const bool on = proc.linked();
    const int n = (int) proc.getMixer().size();
    auto lamp = title.removeFromRight (120.0f);
    auto dot = lamp.removeFromRight (12.0f).withSizeKeepingCentre (10.0f, 10.0f);
    if (on) { g.setColour (green.withAlpha (0.35f)); g.fillEllipse (dot.expanded (4.0f)); }
    g.setColour (on ? green : grey); g.fillEllipse (dot);
    g.setColour (dim); g.setFont (juce::FontOptions (12.0f));
    g.drawText (on ? juce::String (n) + " TRACK" + (n == 1 ? "" : "S") + " LINKED" : "CONNECTING", lamp.withTrimmedRight (6.0f), juce::Justification::centredRight);

    auto body = inner.withTrimmedTop (6.0f);
    if (page == mixerPage)
    {
        const auto& d = proc.getDesk();
        g.setColour (dim); g.setFont (juce::FontOptions (13.0f));
        g.drawText ((d.isSet() ? d.name + "  ·  " + juce::String (d.ch) + " channels" : juce::String ("No console chosen yet"))
                        + "  ·  " + juce::String (strips.linkedCount()) + " with DeskTwin  ·  new tracks appear here as soon as you insert DeskTwin on them",
                    body.removeFromTop (22.0f), juce::Justification::centredLeft);
    }
    else if (page == flowPage)
    {
        g.setColour (dim); g.setFont (juce::FontOptions (13.0f));
        g.drawText ("Live: follows your signal from left to right on every track with DeskTwin. Play or talk into each source to check it.",
                    body.removeFromTop (22.0f), juce::Justification::centredLeft);
    }
    else if (page == trackPage) paintTrackPage (g, body);
    else paintConsolePage (g, body);
}

void DeskTwinEditor::paintTrackPage (juce::Graphics& g, juce::Rectangle<float> page)
{
    auto strip = page.removeFromTop (40.0f).withTrimmedRight (90.0f);
    g.setColour (lcd); g.fillRoundedRectangle (strip, 5.0f);
    g.setColour (lcdText.withAlpha (0.25f)); g.drawRoundedRectangle (strip, 5.0f, 1.0f);
    const auto name = proc.getTrackName();
    g.setColour (name.isEmpty() ? lcdText.withAlpha (0.45f) : lcdText);
    g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 18.0f, juce::Font::bold));
    g.drawText (name.isEmpty() ? "NO TRACK NAME FROM HOST" : name.toUpperCase(), strip.reduced (12.0f, 0.0f), juce::Justification::centredLeft, true);

    g.setColour (dim); g.setFont (juce::FontOptions (12.0f));
    g.drawText ("DESK CHANNEL", juce::Rectangle<float> (page.getX(), page.getY() + 14.0f, 170.0f, 16.0f), juce::Justification::centred);
    g.drawText ("Set the desk channel this track records from, or leave it on Auto.", juce::Rectangle<float> (page.getX() + 200.0f, page.getY() + 60.0f, 420.0f, 40.0f), juce::Justification::topLeft);
    if (! proc.hostSendsName())
        g.drawFittedText ("Your DAW doesn't pass track names to plug-ins (Studio One is one that doesn't). Type the name below.",
                          juce::Rectangle<int> ((int) page.getX() + 200, (int) page.getY() + 110, 460, 40), juce::Justification::topLeft, 3);

    const bool clipping = juce::Time::getMillisecondCounter() - clipAt < 1500;
    auto meter = juce::Rectangle<float> (getWidth() - cheek - 4.0f - 22.0f - 44.0f, faceArea().getY() + 70.0f, 28.0f, faceArea().getHeight() - 104.0f);
    auto clipLamp = juce::Rectangle<float> (meter.getX(), meter.getY() - 18.0f, meter.getWidth(), 10.0f);
    g.setColour (clipping ? red : red.withAlpha (0.15f)); g.fillRoundedRectangle (clipLamp, 3.0f);
    ledMeter (g, meter, shown, hold, clipping, 30);
    g.setColour (clipping ? red : dim); g.setFont (juce::FontOptions (11.0f));
    g.drawText (hold > -60.0f ? juce::String (hold, 1) : juce::String ("-inf"), juce::Rectangle<float> (meter.getX() - 14.0f, meter.getBottom() + 5.0f, 56.0f, 14.0f), juce::Justification::centred);
}

void DeskTwinEditor::paintConsolePage (juce::Graphics& g, juce::Rectangle<float> page)
{
    const auto& d = proc.getDesk();
    g.setColour (ink); g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText (d.isSet() ? "Your console: " + d.name + " (" + juce::String (d.ch) + " channels)" : juce::String ("Which mixer are you connecting to?"),
                page.removeFromTop (30.0f), juce::Justification::centredLeft);
    g.setColour (dim); g.setFont (juce::FontOptions (13.5f));
    g.drawFittedText ("Pick your model and frame size, or enter any channel count. Every DeskTwin in this session uses the same console, and you can switch it any time.",
                      page.removeFromTop (40.0f).toNearestInt(), juce::Justification::topLeft, 2);
    g.setColour (dim); g.setFont (juce::FontOptions (12.0f));
    g.drawText ("MAKER", juce::Rectangle<float> (page.getX(), page.getY() + 8.0f, 200.0f, 14.0f), juce::Justification::left);
    g.drawText ("MODEL", juce::Rectangle<float> (page.getX() + 260.0f, page.getY() + 8.0f, 200.0f, 14.0f), juce::Justification::left);
    g.drawText ("FRAME SIZE", juce::Rectangle<float> (page.getX() + 520.0f, page.getY() + 8.0f, 200.0f, 14.0f), juce::Justification::left);
    g.drawText ("OR ANY OTHER DESK: CHANNELS", juce::Rectangle<float> (page.getX(), page.getY() + 128.0f, 300.0f, 14.0f), juce::Justification::left);
}

void DeskTwinEditor::resized()
{
    const auto face = faceArea().toNearestInt();
    auto top = face.reduced (22, 14).removeFromTop (30);
    auto tabRow = top.withSizeKeepingCentre (500, 28);
    const int tw[4] { 110, 140, 120, 110 };
    for (int i = 0; i < 4; ++i) { tabs[i].setBounds (tabRow.removeFromLeft (tw[i])); tabRow.removeFromLeft (6); }

    const auto body = face.reduced (18, 0).withTrimmedTop (14 + 30 + 6 + 22).withTrimmedBottom (16);
    mixView.setBounds (body);
    strips.setSize (juce::jmax (mixView.getWidth(), strips.getWidth()), mixView.getHeight() - 10);
    flowViewport.setBounds (body);
    flow.setSize (flowViewport.getWidth() - 10, juce::jmax (flow.getHeight(), flowViewport.getHeight()));

    channel.setBounds (face.getX() + 22, face.getY() + 14 + 30 + 8 + 40 + 34, 170, 170);
    manualName.setBounds (face.getX() + 22 + 200, face.getY() + 14 + 30 + 8 + 160, 360, 30);

    const int cx = face.getX() + 22, cy = face.getY() + 14 + 30 + 6 + 30 + 40 + 26;
    maker.setBounds (cx, cy, 240, 32);
    model.setBounds (cx + 260, cy, 240, 32);
    size.setBounds (cx + 520, cy, 160, 32);
    useConsole.setBounds (cx + 520, cy + 46, 200, 34);
    customCh.setBounds (cx, cy + 140, 160, 32);
    useCustom.setBounds (cx + 180, cy + 140, 200, 34);
}
