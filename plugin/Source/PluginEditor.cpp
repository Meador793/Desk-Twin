#include "PluginEditor.h"

namespace
{
    const juce::Colour ink (0xffeef0f3), dim (0xff9aa0aa), green (0xff3ddc6a), red (0xffff3b30), lcd (0xff0c1418), lcdText (0xff7ff7e0), amber (0xfff2a33a);
    constexpr int W = 800, H = 430, cheek = 26;

    void ledMeter (juce::Graphics& g, juce::Rectangle<float> m, float db, float holdDb, bool clipping, int segs)
    {
        g.setColour (juce::Colour (0xff0d0e11)); g.fillRoundedRectangle (m.expanded (3.0f), 4.0f);
        const auto col = DeskTwinLinkEditor::meterColour (clipping);
        const float segH = m.getHeight() / (float) segs;
        const float lit = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f) * (float) segs;
        for (int i = 0; i < segs; ++i)
        {
            auto s = juce::Rectangle<float> (m.getX(), m.getBottom() - (float) (i + 1) * segH, m.getWidth(), segH).reduced (0.0f, 1.0f);
            const bool on = (float) i < lit;
            g.setColour (on ? col : col.withAlpha (0.12f));
            g.fillRoundedRectangle (s, 1.5f);
            if (on) { g.setColour (col.withAlpha (0.22f)); g.fillRoundedRectangle (s.expanded (2.0f, 0.5f), 2.0f); }
        }
        if (holdDb > -60.0f)
        {
            const float hy = m.getBottom() - juce::jlimit (0.0f, 1.0f, (holdDb + 60.0f) / 60.0f) * m.getHeight();
            g.setColour (juce::Colours::white.withAlpha (0.9f)); g.fillRect (m.getX(), hy - 1.0f, m.getWidth(), 2.0f);
        }
    }
}

// ---------- look ----------
void SilverKnobLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&)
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

juce::Label* SilverKnobLook::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setColour (juce::Label::textColourId, ink);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setFont (juce::FontOptions (15.0f, juce::Font::bold));
    return l;
}

void SilverKnobLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool)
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
void MixerStrips::setData (std::vector<DeskTwinLink::Strip> s)
{
    strips = std::move (s);
    const auto now = juce::Time::getMillisecondCounter();
    for (auto& st : strips)
    {
        if (st.clip || st.peakDb > -0.5f) clipAt[st.ch] = now;
        auto& h = hold[st.ch];
        if (st.peakDb >= h.first || now - h.second > 1500) h = { st.peakDb, now };
    }
    setSize (juce::jmax (getParentWidth(), (int) strips.size() * stripW + 8), getHeight());
    repaint();
}

void MixerStrips::paint (juce::Graphics& g)
{
    if (strips.empty())
    {
        g.setColour (dim); g.setFont (juce::FontOptions (15.0f));
        g.drawFittedText ("No channels yet.\nInsert DeskTwin Link on each track you record from the desk,\nor open the DeskTwin app to see your whole console here.",
                          getLocalBounds().reduced (20), juce::Justification::centred, 4);
        return;
    }
    const auto now = juce::Time::getMillisecondCounter();
    for (size_t i = 0; i < strips.size(); ++i)
    {
        const auto& s = strips[i];
        auto r = juce::Rectangle<float> ((float) i * stripW + 4.0f, 2.0f, (float) stripW - 6.0f, (float) getHeight() - 4.0f);

        // Strip body; this track's strip glows.
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff30343c), r.getX(), r.getY(), juce::Colour (0xff1d1f24), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 6.0f);
        if (s.mine)
        {
            g.setColour (amber.withAlpha (0.3f)); g.drawRoundedRectangle (r.expanded (1.5f), 7.0f, 3.0f);
            g.setColour (amber); g.drawRoundedRectangle (r, 6.0f, 1.5f);
        }
        else { g.setColour (juce::Colour (0x55000000)); g.drawRoundedRectangle (r, 6.0f, 1.0f); }

        auto in = r.reduced (5.0f, 6.0f);
        // Channel number badge.
        auto badge = in.removeFromTop (20.0f);
        g.setColour (s.mine ? amber : juce::Colour (0xff4a4f58)); g.fillRoundedRectangle (badge, 4.0f);
        g.setColour (s.mine ? juce::Colour (0xff1d1204) : ink); g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (juce::String (s.ch), badge, juce::Justification::centred);

        // Clip lamp.
        in.removeFromTop (5.0f);
        const bool clipping = now - (clipAt.count (s.ch) ? clipAt.at (s.ch) : 0u) < 1500;
        auto lamp = in.removeFromTop (7.0f).reduced (6.0f, 0.0f);
        g.setColour (clipping ? red : red.withAlpha (0.15f)); g.fillRoundedRectangle (lamp, 2.5f);

        // Scribble strip at the bottom.
        auto name = in.removeFromBottom (40.0f);
        g.setColour (lcd); g.fillRoundedRectangle (name, 4.0f);
        g.setColour (s.name.isEmpty() ? lcdText.withAlpha (0.4f) : lcdText);
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::bold));
        g.drawFittedText (s.name.isEmpty() ? "NO NAME" : s.name.toUpperCase(), name.reduced (3.0f).toNearestInt(), juce::Justification::centred, 3, 0.8f);

        // Peak readout and meter.
        auto pk = in.removeFromBottom (16.0f);
        const float h = hold.count (s.ch) ? hold.at (s.ch).first : -120.0f;
        g.setColour (clipping ? red : dim); g.setFont (juce::FontOptions (11.0f));
        g.drawText (h > -60.0f ? juce::String (h, 1) : juce::String ("-inf"), pk, juce::Justification::centred);
        in.removeFromTop (6.0f); in.removeFromBottom (4.0f);
        ledMeter (g, in.withSizeKeepingCentre (16.0f, in.getHeight()), s.peakDb, h, clipping, 30);
    }
}

// ---------- editor ----------
juce::Colour DeskTwinLinkEditor::meterColour (bool clipping) { return clipping ? red : green; }

DeskTwinLinkEditor::DeskTwinLinkEditor (DeskTwinLink& p)
    : AudioProcessorEditor (p), proc (p), attach (*p.deskChannel, channel)
{
    for (auto* b : { &mixerTab, &trackTab })
    {
        b->setLookAndFeel (&look);
        b->setClickingTogglesState (false);
        b->setColour (juce::TextButton::textColourOffId, ink);
        b->setColour (juce::TextButton::textColourOnId, juce::Colour (0xff1d1204));
        addAndMakeVisible (b);
    }
    mixerTab.onClick = [this] { showMixer (true); };
    trackTab.onClick = [this] { showMixer (false); };

    view.setViewedComponent (&strips, false);
    view.setScrollBarsShown (false, true);
    view.setScrollBarThickness (8);
    addAndMakeVisible (view);

    channel.setLookAndFeel (&look);
    channel.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    channel.textFromValueFunction = [] (double v) { return v < 0.5 ? juce::String ("Auto") : "Ch " + juce::String ((int) v); };
    channel.valueFromTextFunction = [] (const juce::String& t) { return (double) t.retainCharacters ("0123456789").getIntValue(); };
    channel.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 22);
    channel.setTooltip ("Desk channel this track comes from. Auto lets DeskTwin choose.");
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

    setSize (W, H);
    showMixer (true);
    startTimerHz (30);
}

DeskTwinLinkEditor::~DeskTwinLinkEditor()
{
    stopTimer();
    for (juce::Component* c : { (juce::Component*) &mixerTab, (juce::Component*) &trackTab, (juce::Component*) &channel }) c->setLookAndFeel (nullptr);
}

void DeskTwinLinkEditor::showMixer (bool m)
{
    mixerPage = m;
    mixerTab.setToggleState (m, juce::dontSendNotification);
    trackTab.setToggleState (! m, juce::dontSendNotification);
    view.setVisible (m);
    channel.setVisible (! m);
    manualName.setVisible (! m && ! proc.hostSendsName());
    repaint();
}

void DeskTwinLinkEditor::timerCallback()
{
    const auto now = juce::Time::getMillisecondCounter();
    const float pk = proc.getLastPeakDb();
    shown = juce::jmax (pk, shown - 1.2f);
    if (pk >= hold || now - holdAt > 1500) { hold = pk; holdAt = now; }
    if (pk > -0.5f) clipAt = now;
    hue = std::fmod (hue + 0.002f, 1.0f);
    if (mixerPage) strips.setData (proc.getMixer());
    else manualName.setVisible (! proc.hostSendsName());
    repaint();
}

juce::Rectangle<float> DeskTwinLinkEditor::faceArea() const
{
    return getLocalBounds().toFloat().reduced ((float) cheek, 0.0f).reduced (4.0f, 6.0f);
}

void DeskTwinLinkEditor::paintWood (juce::Graphics& g, juce::Rectangle<float> r, int seed) const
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

void DeskTwinLinkEditor::paint (juce::Graphics& g)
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
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.setColour (juce::Colour (0x88000000)); g.drawText ("DeskTwin Link", title.translated (0, 1), juce::Justification::centredLeft);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffd27a), title.getX(), 0, amber, title.getX() + 160, 0, false));
    g.drawText ("DeskTwin Link", title, juce::Justification::centredLeft);

    const bool seen = proc.appSeen();
    auto lamp = title.removeFromRight (170.0f);
    auto dot = lamp.removeFromRight (12.0f).withSizeKeepingCentre (10.0f, 10.0f);
    if (seen) { g.setColour (green.withAlpha (0.35f)); g.fillEllipse (dot.expanded (4.0f)); }
    g.setColour (seen ? green : juce::Colour (0xff5c6068)); g.fillEllipse (dot);
    g.setColour (dim); g.setFont (juce::FontOptions (12.0f));
    g.drawText (seen ? "LINKED TO DESKTWIN" : "OPEN DESKTWIN APP", lamp.withTrimmedRight (6.0f), juce::Justification::centredRight);

    if (mixerPage)
    {
        const auto desk = proc.getDeskName();
        const auto n = strips.data().size();
        g.setColour (dim); g.setFont (juce::FontOptions (13.0f));
        g.drawText ((desk.isNotEmpty() ? desk : juce::String ("This session")) + "  ·  " + juce::String ((int) n) + " track" + (n == 1 ? "" : "s")
                        + (proc.mixerFromApp() ? "  ·  synced with your DAW: new tracks appear here automatically"
                                               : "  ·  tracks with DeskTwin Link appear automatically; open the DeskTwin app for every track"),
                    inner.removeFromTop (22.0f).withTrimmedTop (4.0f), juce::Justification::centredLeft);
    }
    else paintTrackPage (g, inner.withTrimmedTop (8.0f));
}

void DeskTwinLinkEditor::paintTrackPage (juce::Graphics& g, juce::Rectangle<float> page)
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
    g.drawText ("Set the desk channel this track records from, or leave it on Auto.", juce::Rectangle<float> (page.getX() + 200.0f, page.getY() + 60.0f, 360.0f, 40.0f), juce::Justification::topLeft);
    if (! proc.hostSendsName())
        g.drawFittedText ("Your DAW doesn't pass track names to plug-ins (Studio One is one that doesn't). Type the name below, or use Read DAW tracks in the DeskTwin app.",
                          juce::Rectangle<int> ((int) page.getX() + 200, (int) page.getY() + 110, 420, 40), juce::Justification::topLeft, 3);

    const bool clipping = juce::Time::getMillisecondCounter() - clipAt < 1500;
    auto meter = juce::Rectangle<float> (getWidth() - cheek - 4.0f - 22.0f - 44.0f, faceArea().getY() + 70.0f, 28.0f, faceArea().getHeight() - 104.0f);
    auto clipLamp = juce::Rectangle<float> (meter.getX(), meter.getY() - 18.0f, meter.getWidth(), 10.0f);
    g.setColour (clipping ? red : red.withAlpha (0.15f)); g.fillRoundedRectangle (clipLamp, 3.0f);
    ledMeter (g, meter, shown, hold, clipping, 30);
    g.setColour (clipping ? red : dim); g.setFont (juce::FontOptions (11.0f));
    g.drawText (hold > -60.0f ? juce::String (hold, 1) : juce::String ("-inf"), juce::Rectangle<float> (meter.getX() - 14.0f, meter.getBottom() + 5.0f, 56.0f, 14.0f), juce::Justification::centred);
}

void DeskTwinLinkEditor::resized()
{
    const auto face = faceArea().toNearestInt();
    auto top = face.reduced (22, 14).removeFromTop (30);
    auto tabs = top.withSizeKeepingCentre (240, 28);
    mixerTab.setBounds (tabs.removeFromLeft (115));
    trackTab.setBounds (tabs.withTrimmedLeft (10));

    view.setBounds (face.reduced (18, 0).withTrimmedTop (14 + 30 + 26).withTrimmedBottom (16));
    strips.setSize (juce::jmax (view.getWidth(), strips.getWidth()), view.getHeight() - 10);
    channel.setBounds (face.getX() + 22, face.getY() + 14 + 30 + 8 + 40 + 34, 170, 170);
    manualName.setBounds (face.getX() + 22 + 200, face.getY() + 14 + 30 + 8 + 160, 360, 30);
}
