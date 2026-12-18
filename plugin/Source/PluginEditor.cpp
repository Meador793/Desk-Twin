#include "PluginEditor.h"
#include "Gear.h"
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
void MixerStrips::setData (const std::vector<DeskTwin::Strip>& mix)
{
    strips = mix;
    inUse = 0;
    const auto now = juce::Time::getMillisecondCounter();
    for (auto& s : strips)
    {
        inUse += s.inUse ? 1 : 0;
        auto& h = hold[s.ch];
        if (s.peak >= h.first || now - h.second > 1500) h = { s.peak, now };
    }
    setSize (juce::jmax (getParentWidth(), (int) strips.size() * stripW + 8), getHeight());
    repaint();
}

void MixerStrips::mouseUp (const juce::MouseEvent& e)
{
    // Click a name strip to name the channel.
    const int i = (e.x - 4) / stripW;
    if (i >= 0 && i < (int) strips.size() && e.y > getHeight() - 50 && onNameClicked) onNameClicked (strips[(size_t) i].ch);
}

void MixerStrips::paint (juce::Graphics& g)
{
    if (strips.empty())
    {
        g.setColour (dim); g.setFont (juce::FontOptions (15.0f));
        g.drawFittedText ("Choose your console on the CONSOLE page.\nDeskTwin then meters every channel from this one copy.",
                          getLocalBounds().reduced (20), juce::Justification::centred, 4);
        return;
    }
    const auto now = juce::Time::getMillisecondCounter();
    for (size_t i = 0; i < strips.size(); ++i)
    {
        const auto& s = strips[i];
        const bool active = s.connected;
        const int ch = s.ch;
        auto r = juce::Rectangle<float> ((float) i * stripW + 4.0f, 2.0f, (float) stripW - 6.0f, (float) getHeight() - 4.0f);

        g.setGradientFill (juce::ColourGradient (juce::Colour (active ? 0xff30343c : 0xff23262c), r.getX(), r.getY(), juce::Colour (0xff1d1f24), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (juce::Colour (0x55000000)); g.drawRoundedRectangle (r, 6.0f, 1.0f);

        auto in = r.reduced (5.0f, 6.0f);
        auto badge = in.removeFromTop (20.0f);
        g.setColour (juce::Colour (s.inUse ? 0xff4a4f58 : 0xff33363d)); g.fillRoundedRectangle (badge, 4.0f);
        g.setColour (s.inUse ? ink : dim); g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (juce::String (ch), badge, juce::Justification::centred);

        in.removeFromTop (5.0f);
        const bool clipping = active && s.clip;
        auto lamp = in.removeFromTop (7.0f).reduced (6.0f, 0.0f);
        g.setColour (clipping ? red : red.withAlpha (active ? 0.15f : 0.06f)); g.fillRoundedRectangle (lamp, 2.5f);

        auto name = in.removeFromBottom (40.0f);
        g.setColour (lcd); g.fillRoundedRectangle (name, 4.0f);
        g.setColour (s.name.isNotEmpty() ? lcdText : lcdText.withAlpha (0.35f));
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::bold));
        g.drawFittedText (s.name.isNotEmpty() ? s.name.toUpperCase() : ! active ? "NO INPUT" : "IN " + juce::String (s.input),
                          name.reduced (3.0f).toNearestInt(), juce::Justification::centred, 3, 0.8f);

        auto pk = in.removeFromBottom (16.0f);
        const float h = active && hold.count (ch) ? hold.at (ch).first : -120.0f;
        g.setColour (clipping ? red : dim); g.setFont (juce::FontOptions (11.0f));
        g.drawText (! active ? juce::String() : h > -60.0f ? juce::String (h, 1) : juce::String ("-inf"), pk, juce::Justification::centred);
        in.removeFromTop (6.0f); in.removeFromBottom (4.0f);
        ledMeter (g, in.withSizeKeepingCentre (16.0f, in.getHeight()), s.peak, h, clipping, 30, active);
    }
}

// ---------- signal-flow page ----------
void FlowView::setData (const std::vector<DeskTwin::Strip>& mix, const juce::String& deskName, const DeskTwin::Patch& p,
                        const std::vector<DeskTwin::Issue>& setupIssues)
{
    issues = setupIssues;
    strips.clear();
    unused = 0;
    for (auto& s : mix) { if (s.inUse) strips.push_back (s); else ++unused; }   // only channels in use
    patch = p;
    std::stable_sort (strips.begin(), strips.end(), [] (const DeskTwin::Strip& a, const DeskTwin::Strip& b)
                      { return DeskTwin::judge (a).level > DeskTwin::judge (b).level; });
    desk = deskName;
    setSize (getParentWidth(), mapH + issuesHeight() + juce::jmax (1, (int) strips.size()) * laneH + 40);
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
    const juce::String titles[5] { "SOURCES", "CONSOLE", "OUTPUTS", "PATCH BAY", "INTERFACE" };
    const juce::String names[5] { "Mics & instruments", desk.isNotEmpty() ? desk : juce::String ("Your console"), "Buses & direct outs",
                                  patch.mode == DeskTwin::noBay ? juce::String ("Wired direct") : DeskTwin::normalName (patch.mode), "Audio interface inputs" };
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

    // Setup check: mistakes in how things are patched, each with the fix.
    float y = (float) mapH;
    if (! issues.empty())
    {
        g.setColour (ink); g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
        g.drawText ("SETUP CHECK  -  based on your patch bay, interface and gear", juce::Rectangle<float> (0.0f, y, (float) getWidth(), 22.0f), juce::Justification::left);
        y += 30.0f;
        for (auto& is : issues)
        {
            auto box = juce::Rectangle<float> (0.0f, y, (float) getWidth(), (float) issueH - 6.0f);
            y += (float) issueH;
            const auto c = is.level == 2 ? red : is.level == 1 ? amberWarn : juce::Colour (0xff5aa9e6);
            g.setColour (juce::Colour (0xff2a2d34)); g.fillRoundedRectangle (box, 6.0f);
            g.setColour (c); g.fillRoundedRectangle (box.removeFromLeft (5.0f), 2.0f);
            auto in = box.reduced (12.0f, 4.0f);
            g.setColour (c); g.setFont (juce::FontOptions (13.5f, juce::Font::bold));
            g.drawText (is.title, in.removeFromTop (19.0f), juce::Justification::left, true);
            g.setColour (ink.withAlpha (0.85f)); g.setFont (juce::FontOptions (12.5f));
            g.drawText ("Fix: " + is.fix, in, juce::Justification::left, true);
        }
        y += 8.0f;
    }

    if (strips.empty())
    {
        g.setColour (dim); g.setFont (juce::FontOptions (14.0f));
        g.drawFittedText ("Play or talk into your sources. Every channel that gets signal (or that you name) gets a lane here, live, with problems listed first.",
                          juce::Rectangle<int> (0, (int) y, getWidth(), laneH).reduced (10), juce::Justification::centredLeft, 3);
        return;
    }

    // One lane per channel in use.
    const auto& nodes = DeskTwin::flowNodes();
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
            g.drawText (k == 4 ? "Input " + juce::String (s.input) : k == 3 && patch.mode == DeskTwin::noBay ? juce::String ("Direct") : nodes[k], n.reduced (6.0f, 0.0f), juce::Justification::centredLeft, true);
            if (k < 4) { g.setColour (past || (dead && k >= v.node) ? grey : col); g.fillRect (n.getRight(), n.getCentreY() - 1.5f, 18.0f, 3.0f); }
        }
        in.removeFromTop (5.0f);
        g.setFont (juce::FontOptions (12.5f));
        if (v.level > 0)
        {
            g.setColour (v.level == 2 ? juce::Colour (0xffffc9ca) : juce::Colour (0xfff5dc8e));
            // With a patch bay map, name the exact patch point and input instead of the general walk-through.
            const auto advice = DeskTwin::patchAdvice (v, DeskTwin::patchFor (patch, s.ch));
            g.drawFittedText ((dead ? "Signal stops at " : "At ") + nodes[v.node].toLowerCase() + ": " + v.title + ". "
                                  + (advice.isNotEmpty() && dead ? advice : v.hint + (advice.isNotEmpty() ? " " + advice : juce::String())),
                              in.toNearestInt(), juce::Justification::topLeft, 3, 0.9f);
        }
        else
        {
            g.setColour (dim);
            g.drawText ("Peak " + juce::String (s.peak3, 1) + " dBFS over the last 3 seconds. Signal reaches interface input " + juce::String (s.input) + " cleanly.", in, juce::Justification::topLeft);
        }
    }
    if (unused > 0)
    {
        g.setColour (dim); g.setFont (juce::FontOptions (12.5f));
        g.drawText (juce::String (unused) + " more channel" + (unused == 1 ? "" : "s") + " not in use (no signal yet, no name). They appear here as soon as they get signal.",
                    juce::Rectangle<float> (0.0f, y, (float) getWidth(), 24.0f), juce::Justification::left);
    }
}

// ---------- patch bay page ----------
namespace
{
    void styleEditor (juce::TextEditor& t)
    {
        t.setFont (juce::FontOptions (13.5f));
        t.setColour (juce::TextEditor::backgroundColourId, lcd);
        t.setColour (juce::TextEditor::textColourId, lcdText);
        t.setColour (juce::TextEditor::outlineColourId, lcdText.withAlpha (0.25f));
        t.setColour (juce::TextEditor::focusedOutlineColourId, amber);
        t.setSelectAllWhenFocused (true);
    }
    const int perRowChoices[] { 12, 16, 24, 32, 48, 96 };
}

// ---------- virtual patch bay ----------
juce::Point<int> PatchBayPage::parseJack (const juce::String& jack, const DeskTwin::Patch& p)
{
    // "Row 3, jack 12" (the layout's own wording; also what users type). Anything else isn't drawn on the bay.
    const auto t = jack.toLowerCase();
    if (! t.startsWith ("row") || ! t.contains ("jack")) return { -1, -1 };
    const int row = t.fromFirstOccurrenceOf ("row", false, false).getIntValue();
    const int j = t.fromLastOccurrenceOf ("jack", false, false).getIntValue();
    if (row < p.firstRow || j < 1 || j > p.perRow) return { -1, -1 };
    return { row - p.firstRow, j - 1 };
}

juce::Point<int> PatchBayPage::outJack (const DeskTwin::Patch& p, int ch)
{
    const auto pt = DeskTwin::patchFor (p, ch);
    return pt.normal == DeskTwin::noBay ? juce::Point<int> { -1, -1 } : parseJack (pt.jack, p);
}

juce::Point<int> PatchBayPage::inJack (const DeskTwin::Patch& p, int input)
{
    const int pos = input - p.firstInput;   // the layout puts input firstInput + k under bay position k
    return pos < 0 ? juce::Point<int> { -1, -1 } : juce::Point<int> { pos / p.perRow, pos % p.perRow };
}

bool PatchBayPage::needsCable (const DeskTwin::Patch& p, int ch)
{
    const auto pt = DeskTwin::patchFor (p, ch);
    if (pt.normal == DeskTwin::noBay) return false;
    for (auto& id : pt.gear) if (! gearIsPreamp (id)) return true;   // patched out through outboard gear
    return pt.normal == DeskTwin::notNormalled || outJack (p, ch) != inJack (p, pt.input);
}

struct PatchBayPage::BayView final : public juce::Component
{
    explicit BayView (PatchBayPage& o) : owner (o) {}
    static constexpr int labelW = 60;
    int pairH = 104;   // grows with the window: bigger jacks on a bigger bay
    PatchBayPage& owner;
    int dragCh = 0; juce::Point<float> dragAt;

    int pairs() const
    {
        const auto& p = owner.proc.getPatch();
        const int n = owner.proc.getDesk().isSet() ? owner.proc.getDesk().ch : 24;
        int most = (n - 1) / p.perRow;
        for (int ch = 1; ch <= n; ++ch) most = juce::jmax (most, outJack (p, ch).x, inJack (p, DeskTwin::patchFor (p, ch).input).x);
        return juce::jlimit (1, 16, most + 1);
    }
    float jackW() const { return ((float) getWidth() - labelW - 12.0f) / (float) owner.proc.getPatch().perRow; }
    void resized() override { pairH = juce::jlimit (104, 150, (int) (jackW() * 2.6f)); }

    // Outboard units in channel chains (front-end preamps sit before the console, so they're not on the bay).
    struct Unit { int ch; juce::String id; juce::Rectangle<float> box; };
    static constexpr int unitW = 104, unitH = 60, unitTop = 28, unitGap = 8, lineH = unitH + 26;
    std::vector<Unit> units() const
    {
        // Each channel's chain is placed under its out jack when there's room, so cables stay short.
        std::vector<Unit> u;
        const auto& p = owner.proc.getPatch();
        if (p.mode == DeskTwin::noBay) return u;
        const int n = owner.proc.getDesk().isSet() ? owner.proc.getDesk().ch : 24;
        const float top = (float) (pairs() * pairH + unitTop), right = (float) getWidth() - 8.0f;
        float cursor = (float) labelW; int line = 0;
        for (int ch = 1; ch <= n; ++ch)
        {
            const auto o = outJack (p, ch);
            float x = o.x >= 0 ? juce::jmax (cursor, centre (o, true).x - 24.0f) : cursor;
            for (auto& id : DeskTwin::patchFor (p, ch).gear)
            {
                if (gearIsPreamp (id)) continue;
                if (x + unitW > right) { ++line; x = (float) labelW; }
                u.push_back ({ ch, id, { x, top + (float) line * lineH, (float) unitW, (float) unitH } });
                x += unitW + unitGap; cursor = x;
            }
        }
        return u;
    }
    int totalHeight() const
    {
        const auto u = units();
        return pairs() * pairH + (u.empty() ? 0 : unitTop + (int) ((u.back().box.getY() - (pairs() * pairH + unitTop)) / lineH + 1) * lineH) + 24;
    }
    static juce::Point<float> unitIn (juce::Rectangle<float> b)  { return { b.getX() + 16.0f, b.getBottom() - 14.0f }; }
    static juce::Point<float> unitOut (juce::Rectangle<float> b) { return { b.getRight() - 16.0f, b.getBottom() - 14.0f }; }
    juce::Point<float> centre (juce::Point<int> j, bool top) const
    {
        const float gap = (float) pairH * 0.36f;   // distance between a top jack and its bottom jack
        return { labelW + jackW() * ((float) j.y + 0.5f), (float) j.x * pairH + (top ? 34.0f : 34.0f + gap) };
    }
    static juce::Colour cableColour (int ch)
    {
        static const juce::uint32 c[] { 0xffe8453c, 0xfff2a33a, 0xfff4d03f, 0xff3fbf5f, 0xff38a8e0, 0xff8e5cd9, 0xffe85aa6, 0xfff5f5f5 };
        return juce::Colour (c[(ch - 1) % 8]);
    }

    void paint (juce::Graphics& g) override
    {
        const auto& p = owner.proc.getPatch();
        const int n = owner.proc.getDesk().isSet() ? owner.proc.getDesk().ch : 24;
        if (p.mode == DeskTwin::noBay)
        {
            g.setColour (dim); g.setFont (juce::FontOptions (15.0f));
            g.drawFittedText ("No patch bay: every channel is wired straight to the interface.\nChoose \"Patch bay, normalled\" (or how yours is wired) in step 1 to see your bay here.",
                              getLocalBounds().reduced (20), juce::Justification::centred, 3);
            return;
        }
        std::map<int, int> level;   // channel -> 0 ok, 1 check, 2 problem, -1 unused
        for (auto& s : owner.proc.getMixer()) level[s.ch] = s.inUse ? DeskTwin::judge (s).level : -1;
        const float jw = jackW(), r = juce::jlimit (3.5f, 11.0f, jw * 0.3f);

        for (int pr = 0; pr < pairs(); ++pr)
        {
            // Rack strip with ears and screws.
            auto strip = juce::Rectangle<float> (0.0f, (float) pr * pairH + 4.0f, (float) getWidth() - 4.0f, (float) pairH - 10.0f);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3e46), 0, strip.getY(), juce::Colour (0xff22252b), 0, strip.getBottom(), false));
            g.fillRoundedRectangle (strip, 5.0f);
            g.setColour (juce::Colour (0x66000000)); g.drawRoundedRectangle (strip, 5.0f, 1.0f);
            for (float sy : { strip.getY() + 10.0f, strip.getBottom() - 10.0f })
                for (float sx : { 10.0f, strip.getRight() - 10.0f })
                { g.setColour (juce::Colour (0xffb8bcc4)); g.fillEllipse (sx - 3.5f, sy - 3.5f, 7.0f, 7.0f); g.setColour (juce::Colour (0xff60646c)); g.drawLine (sx - 2.5f, sy, sx + 2.5f, sy, 1.0f); }
            g.setColour (dim); g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
            g.drawText ("ROW " + juce::String (p.firstRow + pr), 18, (int) strip.getY() + 6, labelW - 18, 12, juce::Justification::left);
            g.setFont (juce::FontOptions (9.5f));
            g.drawText ("OUTS", 18, (int) centre ({ pr, 0 }, true).y - 6, labelW - 18, 12, juce::Justification::left);
            g.drawText ("INPUTS", 18, (int) centre ({ pr, 0 }, false).y - 6, labelW - 18, 12, juce::Justification::left);

            for (int j = 0; j < p.perRow; ++j)
            {
                const int ch = pr * p.perRow + j + 1;   // the layout's channel at this position
                const auto top = centre ({ pr, j }, true), bot = centre ({ pr, j }, false);
                // Normal link between the pair (dotted = half-normalled; none = not normalled).
                if (p.mode != DeskTwin::notNormalled)
                {
                    g.setColour (juce::Colour (0x55c8ccd4));
                    const float dash[] { 2.0f, p.mode == DeskTwin::halfNormalled ? 3.0f : 0.01f };
                    g.drawDashedLine ({ top.x, top.y + r + 1, bot.x, bot.y - r - 1 }, dash, 2, 1.0f);
                }
                for (auto c : { top, bot })
                {
                    g.setColour (juce::Colour (0xffc9ced6)); g.fillEllipse (c.x - r - 1.5f, c.y - r - 1.5f, 2 * r + 3, 2 * r + 3);
                    g.setColour (juce::Colour (0xff0b0c0e)); g.fillEllipse (c.x - r * 0.6f, c.y - r * 0.6f, r * 1.2f, r * 1.2f);
                }
                g.setFont (juce::FontOptions (9.0f));
                g.setColour (ch <= n ? ink.withAlpha (0.85f) : dim.withAlpha (0.4f));
                g.drawText (juce::String (ch), juce::Rectangle<float> (top.x - jw / 2, top.y - r - 14, jw, 11), juce::Justification::centred);
                g.setColour (dim);
                g.drawText (juce::String (p.firstInput + pr * p.perRow + j), juce::Rectangle<float> (bot.x - jw / 2, bot.y + r + 3, jw, 11), juce::Justification::centred);
            }
        }

        // Status rings on each channel's out jack, then the patch cables on top.
        for (auto& is : owner.proc.checkSetup())      // setup issues: ring the interface inputs involved
            for (int in : is.inputs)
                if (const auto j = inJack (p, in); j.x >= 0 && j.x < pairs() && is.level > 0)
                {
                    const auto c = centre (j, false);
                    g.setColour (is.level == 2 ? red : amberWarn);
                    g.drawEllipse (c.x - r - 3, c.y - r - 3, 2 * r + 6, 2 * r + 6, 2.0f);
                }
        for (int ch = 1; ch <= n; ++ch)
        {
            const auto o = outJack (p, ch);
            if (o.x < 0 || ! level.count (ch) || level[ch] < 0) continue;
            const auto c = centre (o, true);
            g.setColour (level[ch] == 2 ? red : level[ch] == 1 ? amberWarn : green);
            g.drawEllipse (c.x - r - 3, c.y - r - 3, 2 * r + 6, 2 * r + 6, 1.6f);
        }
        // Outboard rack: each unit with IN/OUT jacks; its channel's chain is cabled through it.
        const auto us = units();
        if (! us.empty())
        {
            const float y = (float) pairs() * pairH;
            g.setColour (dim); g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
            g.drawText ("OUTBOARD", 18, (int) y + 6, 200, 14, juce::Justification::left);
            for (size_t i = 0; i < us.size(); ++i)
            {
                const auto b = us[i].box;
                const auto* m = findGear (us[i].id);
                const auto face = m == nullptr ? juce::Colour (0xff4a4f58)
                                : m->type == GearModel::eq ? juce::Colour (0xff3d5a73)
                                : m->type == GearModel::limiter ? juce::Colour (0xff6b3a3a)
                                : m->type == GearModel::compressor ? juce::Colour (0xff5b5f68) : juce::Colour (0xff4a4f58);
                g.setGradientFill (juce::ColourGradient (face.brighter (0.25f), b.getX(), b.getY(), face.darker (0.4f), b.getX(), b.getBottom(), false));
                g.fillRoundedRectangle (b, 4.0f);
                g.setColour (juce::Colour (0x88000000)); g.drawRoundedRectangle (b, 4.0f, 1.0f);
                g.setColour (cableColour (us[i].ch)); g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
                g.drawText ("CH " + juce::String (us[i].ch), b.withTrimmedTop (b.getHeight() - 22.0f), juce::Justification::centred);
                g.setColour (dim); g.setFont (juce::FontOptions (8.5f));
                g.drawText ("IN", juce::Rectangle<float> (b.getX() + 4, b.getBottom() + 2, 24, 10), juce::Justification::centred);
                g.drawText ("OUT", juce::Rectangle<float> (b.getRight() - 28, b.getBottom() + 2, 24, 10), juce::Justification::centred);
                for (auto c : { unitIn (b), unitOut (b) })
                {
                    g.setColour (juce::Colour (0xffc9ced6)); g.fillEllipse (c.x - r - 1.5f, c.y - r - 1.5f, 2 * r + 3, 2 * r + 3);
                    g.setColour (juce::Colour (0xff0b0c0e)); g.fillEllipse (c.x - r * 0.6f, c.y - r * 0.6f, r * 1.2f, r * 1.2f);
                }
            }
        }

        for (int ch = 1; ch <= n; ++ch)
        {
            const auto o = outJack (p, ch), i = inJack (p, DeskTwin::patchFor (p, ch).input);
            if (o.x < 0 || ch == dragCh) continue;
            // Chain through this channel's outboard units, else a straight patch where one is needed.
            std::vector<juce::Rectangle<float>> chain;
            for (auto& un : us) if (un.ch == ch) chain.push_back (un.box);
            if (! chain.empty())
            {
                auto from = centre (o, true);
                for (auto& b : chain) { drawCable (g, from, unitIn (b), cableColour (ch), r); from = unitOut (b); }
                if (i.x >= 0) drawCable (g, from, centre (i, false), cableColour (ch), r);
            }
            else if (needsCable (p, ch) && i.x >= 0) drawCable (g, centre (o, true), centre (i, false), cableColour (ch), r);
        }
        for (auto& un : us)   // keep unit labels readable over the cables
        {
            g.setColour (juce::Colour (0xcc1d1f24)); g.fillRoundedRectangle (un.box.reduced (14.0f, 0.0f).withTrimmedTop (3.0f).withHeight (20.0f), 3.0f);
            g.setColour (ink); g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
            g.drawFittedText (gearName (un.id), un.box.reduced (16.0f, 4.0f).withHeight (18.0f).toNearestInt(), juce::Justification::centred, 1, 0.7f);
        }
        if (dragCh > 0) drawCable (g, centre (outJack (p, dragCh), true), dragAt, cableColour (dragCh), r);

        g.setColour (dim); g.setFont (juce::FontOptions (12.0f));
        g.drawText ("Top: console outs (rings show signal: green OK, amber check, red problem). Bottom: interface inputs. Drag from a top jack to a bottom jack to re-patch.",
                    0, totalHeight() - 22, getWidth(), 18, juce::Justification::left);
    }

    static void drawCable (juce::Graphics& g, juce::Point<float> a, juce::Point<float> b, juce::Colour c, float r)
    {
        // A short TRS patch cable: plugs at both ends, sagging between them.
        juce::Path cable;
        const float sag = 16.0f + std::abs (b.x - a.x) * 0.12f;
        cable.startNewSubPath (a);
        cable.cubicTo (a.x, juce::jmax (a.y, b.y) + sag, b.x, juce::jmax (a.y, b.y) + sag, b.x, b.y);
        g.setColour (juce::Colour (0x66000000)); g.strokePath (cable, juce::PathStrokeType (r * 0.9f + 2.0f), juce::AffineTransform::translation (1.5f, 2.0f));
        g.setColour (c.darker (0.25f)); g.strokePath (cable, juce::PathStrokeType (r * 0.9f + 1.0f));
        g.setColour (c); g.strokePath (cable, juce::PathStrokeType (r * 0.5f));
        for (auto pt : { a, b })
        {
            g.setColour (juce::Colour (0xff2a2c31)); g.fillEllipse (pt.x - r - 1, pt.y - r - 1, 2 * r + 2, 2 * r + 2);
            g.setColour (c); g.fillEllipse (pt.x - r * 0.7f, pt.y - r * 0.7f, r * 1.4f, r * 1.4f);
            g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillEllipse (pt.x - r * 0.45f, pt.y - r * 0.55f, r * 0.5f, r * 0.4f);
        }
    }

    // Which jack is under the mouse: {pair, jack} and whether it's the top (out) row.
    bool hit (juce::Point<float> m, juce::Point<int>& j, bool& top) const
    {
        const auto& p = owner.proc.getPatch();
        for (int pr = 0; pr < pairs(); ++pr)
            for (int k = 0; k < p.perRow; ++k)
                for (bool t : { true, false })
                    if (centre ({ pr, k }, t).getDistanceFrom (m) < juce::jmax (8.0f, jackW() * 0.45f)) { j = { pr, k }; top = t; return true; }
        return false;
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const auto& p = owner.proc.getPatch();
        juce::Point<int> j; bool top = false;
        if (p.mode == DeskTwin::noBay || ! hit (e.position, j, top) || ! top) return;
        const int n = owner.proc.getDesk().isSet() ? owner.proc.getDesk().ch : 24;
        for (int ch = 1; ch <= n; ++ch) if (outJack (p, ch) == j) { dragCh = ch; dragAt = e.position; repaint(); return; }
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (dragCh > 0) { dragAt = e.position; repaint(); } }
    void mouseUp (const juce::MouseEvent& e) override
    {
        juce::Point<int> j; bool top = false;
        if (dragCh > 0 && hit (e.position, j, top) && ! top)
        {
            auto p = owner.proc.getPatch();
            auto& ed = p.edits[dragCh];
            ed.input = p.firstInput + j.x * p.perRow + j.y;   // the input under that bottom jack
            owner.proc.setPatch (p);
            owner.shownRev = -1;
            owner.refresh();
        }
        dragCh = 0; repaint();
    }
};

PatchBayPage::~PatchBayPage() = default;

void PatchBayPage::showBay (bool b)
{
    bayButton.setToggleState (b, juce::dontSendNotification);
    listButton.setToggleState (! b, juce::dontSendNotification);
    bayScroll.setVisible (b); view.setVisible (! b);
    repaint();
}

PatchBayPage::PatchBayPage (DeskTwin& p) : proc (p)
{
    bay = std::make_unique<BayView> (*this);
    bayScroll.setViewedComponent (bay.get(), false);
    bayScroll.setScrollBarsShown (true, false);
    bayScroll.setScrollBarThickness (8);
    addChildComponent (bayScroll);
    bayButton.onClick = [this] { showBay (true); };
    listButton.onClick = [this] { showBay (false); };
    addAndMakeVisible (bayButton); addAndMakeVisible (listButton);
    mode.addItemList ({ "No patch bay: desk goes straight to the interface", "Patch bay, normalled", "Patch bay, half-normalled", "Patch bay, not normalled (always patched)" }, 1);
    for (int n : perRowChoices) perRow.addItem (juce::String (n) + " jacks per row", n);
    for (auto* sl : { &firstRow, &firstInput })
    {
        sl->setRange (1, sl == &firstRow ? 99 : 128, 1);
        sl->setColour (juce::Slider::textBoxTextColourId, ink);
        sl->onValueChange = [this] { commit(); };
    }
    mode.onChange = [this] { commit(); };
    perRow.onChange = [this] { commit(); };
    clearEdits.onClick = [this]
    {
        auto pt = proc.getPatch(); pt.edits.clear(); proc.setPatch (pt);
        shownRev = -1; refresh();
    };
    for (juce::Component* c : { (juce::Component*) &mode, (juce::Component*) &perRow, (juce::Component*) &firstRow, (juce::Component*) &firstInput, (juce::Component*) &clearEdits })
        addAndMakeVisible (c);
    view.setViewedComponent (&list, false);
    view.setScrollBarsShown (true, false);
    view.setScrollBarThickness (8);
    addChildComponent (view);
    refresh();
    showBay (true);
}

void PatchBayPage::rebuildRows()
{
    const int n = proc.getDesk().isSet() ? proc.getDesk().ch : 24;
    shownChannels = n;
    rows.clear();
    for (int ch = 1; ch <= n; ++ch)
    {
        auto r = std::make_unique<Row>();
        r->ch = ch;
        r->chLabel.setText ("Ch " + juce::String (ch), juce::dontSendNotification);
        r->chLabel.setColour (juce::Label::textColourId, ink);
        r->chLabel.setFont (juce::FontOptions (14.0f, juce::Font::bold));
        styleEditor (r->name); styleEditor (r->jack); styleEditor (r->input);
        r->name.setInputRestrictions (40);
        r->name.setTextToShowWhenEmpty ("Name", dim);
        r->name.onTextChange = [this, ch, n = &r->name] { proc.setChannelName (ch, n->getText()); };
        r->gear.onClick = [this, ch] { gearMenu (ch); };
        r->input.setInputRestrictions (3, "0123456789");
        r->jack.setInputRestrictions (24);
        r->normal.addItemList ({ "Same as setup", "No patch bay", "Normalled", "Half-normalled", "Not normalled" }, 1);
        r->jack.onTextChange = [this] { commit(); };
        r->input.onTextChange = [this] { commit(); };
        r->normal.onChange = [this] { commit(); };
        for (juce::Component* c : { (juce::Component*) &r->chLabel, (juce::Component*) &r->name, (juce::Component*) &r->jack, (juce::Component*) &r->input, (juce::Component*) &r->normal, (juce::Component*) &r->gear })
            r->addAndMakeVisible (c);
        list.addAndMakeVisible (*r);
        rows.push_back (std::move (r));
    }
    resized();
}

void PatchBayPage::loadFromPatch()
{
    const juce::ScopedValueSetter<bool> busy (loading, true);
    const auto& pt = proc.getPatch();
    mode.setSelectedId (pt.mode + 1, juce::dontSendNotification);
    perRow.setSelectedId (pt.perRow, juce::dontSendNotification);
    if (perRow.getSelectedId() == 0) perRow.setText (juce::String (pt.perRow) + " jacks per row", juce::dontSendNotification);
    firstRow.setValue (pt.firstRow, juce::dontSendNotification);
    firstInput.setValue (pt.firstInput, juce::dontSendNotification);
    const bool bay = pt.mode != DeskTwin::noBay;
    perRow.setEnabled (bay); firstRow.setEnabled (bay);
    for (auto& r : rows)
    {
        // Empty boxes show the value the setup gives (dim); typed values override it.
        auto layoutOnly = pt; layoutOnly.edits.clear();
        const auto def = DeskTwin::patchFor (layoutOnly, r->ch);
        const auto it = pt.edits.find (r->ch);
        const DeskTwin::PatchEdit e = it != pt.edits.end() ? it->second : DeskTwin::PatchEdit {};
        const bool rowBay = (e.normal >= 0 ? e.normal : pt.mode) != DeskTwin::noBay;
        r->jack.setTextToShowWhenEmpty (rowBay ? (def.jack.isNotEmpty() ? def.jack : juce::String ("e.g. Row 3, jack 5")) : juce::String ("(no patch bay)"), dim);
        r->input.setTextToShowWhenEmpty (juce::String (def.input), dim);
        if (! r->jack.hasKeyboardFocus (true))  r->jack.setText (e.jack, false);
        if (! r->input.hasKeyboardFocus (true)) r->input.setText (e.input > 0 ? juce::String (e.input) : juce::String(), false);
        r->normal.setSelectedId (e.normal + 2, juce::dontSendNotification);
        r->jack.setEnabled (rowBay);
        juce::StringArray names; for (auto& id : e.gear) names.add (gearName (id));
        r->gear.setButtonText (names.isEmpty() ? juce::String ("+ GEAR") : names.joinIntoString (" > "));
        r->gear.setTooltip (names.joinIntoString (" > "));
    }
    clearEdits.setEnabled (! pt.edits.empty());
}

void PatchBayPage::commit()
{
    if (loading) return;
    DeskTwin::Patch pt = proc.getPatch();
    pt.mode = juce::jmax (0, mode.getSelectedId() - 1);
    if (perRow.getSelectedId() > 0) pt.perRow = perRow.getSelectedId();
    pt.firstRow = (int) firstRow.getValue();
    pt.firstInput = (int) firstInput.getValue();
    const auto old = pt.edits;
    pt.edits.clear();
    for (auto& r : rows)
    {
        DeskTwin::PatchEdit e { r->input.getText().getIntValue(), r->jack.getText().trim(), r->normal.getSelectedId() - 2 };
        if (auto it = old.find (r->ch); it != old.end()) e.gear = it->second.gear;   // edited with its own menu
        if (! e.isEmpty()) pt.edits[r->ch] = e;
    }
    if (pt == proc.getPatch()) return;
    proc.setPatch (pt);
    shownRev = proc.getPatch().rev;
    loadFromPatch(); // refresh the dim defaults
}

void PatchBayPage::refresh()
{
    if (bayScroll.isVisible()) { bay->setSize (bayScroll.getWidth() - 10, bay->totalHeight()); bay->repaint(); }
    if (shownChannels != (proc.getDesk().isSet() ? proc.getDesk().ch : 24)) { rebuildRows(); shownRev = -1; }
    if (shownRev != proc.getPatch().rev) { shownRev = proc.getPatch().rev; loadFromPatch(); }
    for (auto& r : rows)
        if (! r->name.hasKeyboardFocus (true) && r->name.getText() != proc.getChannelName (r->ch))
            r->name.setText (proc.getChannelName (r->ch), false);
}

void PatchBayPage::gearMenu (int ch)
{
    // Catalog grouped by type, then maker; picking a unit adds it to the end of the channel's chain.
    juce::PopupMenu menu;
    std::map<int, std::map<juce::String, juce::PopupMenu>> byType;
    const auto& cat = gearCatalog();
    for (int i = 0; i < (int) cat.size(); ++i) byType[(int) cat[(size_t) i].type][cat[(size_t) i].maker].addItem (100 + i, cat[(size_t) i].model);
    for (auto& [type, makers] : byType)
    {
        juce::PopupMenu sub;
        for (auto& [maker, items] : makers) sub.addSubMenu (maker, items);
        menu.addSubMenu (gearTypeName ((GearModel::Type) type), sub);
    }
    menu.addItem (1, "Other unit (type its name)...");
    const auto cur = DeskTwin::patchFor (proc.getPatch(), ch).gear;
    menu.addSeparator();
    for (int i = 0; i < cur.size(); ++i) menu.addItem (2000 + i, "Remove " + gearName (cur[i]));
    menu.addItem (3, "Clear chain", cur.size() > 0);

    juce::Component::SafePointer<PatchBayPage> safe (this);
    auto apply = [safe, ch] (std::function<void (juce::StringArray&)> change)
    {
        if (safe == nullptr) return;
        auto p = safe->proc.getPatch();
        change (p.edits[ch].gear);
        if (p.edits[ch].isEmpty()) p.edits.erase (ch);
        safe->proc.setPatch (p);
        safe->shownRev = -1; safe->refresh();
    };
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (rows[(size_t) ch - 1]->gear), [safe, apply] (int r)
    {
        if (safe == nullptr || r == 0) return;
        if (r >= 100 && r < 2000) apply ([id = juce::String (gearCatalog()[(size_t) r - 100].id)] (juce::StringArray& g) { if (g.size() < 8) g.add (id); });
        else if (r >= 2000) apply ([r] (juce::StringArray& g) { g.remove (r - 2000); });
        else if (r == 3) apply ([] (juce::StringArray& g) { g.clear(); });
        else if (r == 1)
        {
            auto* w = new juce::AlertWindow ("Add outboard unit", "Name of the unit (e.g. Fairchild 670)", juce::MessageBoxIconType::NoIcon, safe.getComponent());
            w->addTextEditor ("name", {});
            w->addButton ("Add", 1, juce::KeyPress (juce::KeyPress::returnKey));
            w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
            w->enterModalState (true, juce::ModalCallbackFunction::create ([w, apply] (int ok)
            {
                const auto n = w->getTextEditorContents ("name").trim().removeCharacters (";~|+").substring (0, 30);
                if (ok == 1 && n.isNotEmpty()) apply ([n] (juce::StringArray& g) { if (g.size() < 8) g.add ("custom:" + n); });
            }), true);
        }
    });
}

void PatchBayPage::paint (juce::Graphics& g)
{
    g.setColour (dim); g.setFont (juce::FontOptions (11.5f));
    g.drawText ("1. HOW IS IT WIRED?", 0, 0, 330, 14, juce::Justification::left);
    g.drawText ("2. JACKS PER ROW", 344, 0, 150, 14, juce::Justification::left);
    g.drawText ("3. CH 1 IS ON ROW", 508, 0, 120, 14, juce::Justification::left);
    g.drawText ("4. CH 1 GOES TO INPUT", 640, 0, 150, 14, juce::Justification::left);
    g.setFont (juce::FontOptions (12.5f));
    g.drawText (bayScroll.isVisible() ? "That lays out your bay. Drag a cable to re-patch, or use LIST to type exceptions."
                                 : "That fills in every channel. Only type in a box for a channel wired differently.",
                0, 50, getWidth() - 400, 16, juce::Justification::left);
    if (bayScroll.isVisible()) return;
    g.setColour (dim); g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    const int y = setupH - 18;
    g.drawText ("CHANNEL", 6, y, 80, 14, juce::Justification::left);
    g.drawText ("NAME", 76, y, 140, 14, juce::Justification::left);
    g.drawText ("PATCH POINT", 222, y, 150, 14, juce::Justification::left);
    g.drawText ("INPUT", 378, y, 70, 14, juce::Justification::left);
    g.drawText ("NORMALLING", 456, y, 150, 14, juce::Justification::left);
    g.drawText ("OUTBOARD GEAR", 614, y, 200, 14, juce::Justification::left);
}

void PatchBayPage::resized()
{
    mode.setBounds (0, 16, 330, 28);
    perRow.setBounds (344, 16, 150, 28);
    firstRow.setBounds (508, 16, 118, 28);
    firstInput.setBounds (640, 16, 118, 28);
    clearEdits.setBounds (getWidth() - 140, 46, 140, 24);
    listButton.setBounds (getWidth() - 140 - 8 - 70, 46, 70, 24);
    bayButton.setBounds (getWidth() - 140 - 8 - 70 - 4 - 100, 46, 100, 24);
    view.setBounds (0, setupH, getWidth(), getHeight() - setupH);
    bayScroll.setBounds (0, setupH - 16, getWidth(), getHeight() - setupH + 16);
    bay->setSize (bayScroll.getWidth() - 10, bay->totalHeight());
    list.setSize (view.getWidth() - 10, (int) rows.size() * rowH);
    for (size_t i = 0; i < rows.size(); ++i) rows[i]->setBounds (0, (int) i * rowH, list.getWidth(), rowH);
}

void PatchBayPage::Row::resized()
{
    chLabel.setBounds (2, 3, 70, 24);
    name.setBounds (72, 3, 142, 24);
    jack.setBounds (222, 3, 148, 24);
    input.setBounds (378, 3, 70, 24);
    normal.setBounds (456, 3, 150, 24);
    gear.setBounds (614, 3, juce::jmax (80, getWidth() - 618), 24);
}

// ---------- editor ----------
juce::Colour DeskTwinEditor::meterColour (bool clipping) { return clipping ? red : green; }

DeskTwinEditor::DeskTwinEditor (DeskTwin& p)
    : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);
    for (int i = 0; i < numTabs; ++i)
    {
        tabs[i].setClickingTogglesState (false);
        tabs[i].onClick = [this, i] { showPage ((Page) i); };
        addAndMakeVisible (tabs[i]);
    }

    mixView.setViewedComponent (&strips, false);
    mixView.setScrollBarsShown (false, true);
    mixView.setScrollBarThickness (8);
    addChildComponent (mixView);
    strips.onNameClicked = [this] (int ch) { renameChannel (ch); };
    flowViewport.setViewedComponent (&flow, false);
    flowViewport.setScrollBarsShown (true, false);
    flowViewport.setScrollBarThickness (8);
    addChildComponent (flowViewport);
    addChildComponent (patchBay);

    // Input page: where DeskTwin listens.
    useInterface.onClick = [this] { proc.setSource (DeskTwin::interfaceSource); showPage (inputPage); };
    useTrack.onClick = [this] { proc.setSource (DeskTwin::trackSource); showPage (inputPage); };
    deviceSelector.setColour (juce::Label::textColourId, ink);
    for (juce::Component* c : { (juce::Component*) &useInterface, (juce::Component*) &useTrack, (juce::Component*) &deviceSelector })
        addChildComponent (c);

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

    const int w = proc.uiWidth, h = proc.uiHeight;   // read first: resized() below overwrites them
    setResizable (true, true);
    setResizeLimits (W, H, 2400, 1400);
    setSize (w, h);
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
    for (int i = 0; i < numTabs; ++i) tabs[i].setToggleState (i == (int) p, juce::dontSendNotification);
    patchBay.setVisible (p == patchPage);
    mixView.setVisible (p == mixerPage);
    flowViewport.setVisible (p == flowPage);
    const bool iface = proc.getSource() == DeskTwin::interfaceSource;
    useInterface.setToggleState (iface, juce::dontSendNotification);
    useTrack.setToggleState (! iface, juce::dontSendNotification);
    useInterface.setVisible (p == inputPage); useTrack.setVisible (p == inputPage);
    deviceSelector.setVisible (p == inputPage && iface);
    for (juce::Component* c : { (juce::Component*) &maker, (juce::Component*) &model, (juce::Component*) &size, (juce::Component*) &customCh,
                                (juce::Component*) &useConsole, (juce::Component*) &useCustom })
        c->setVisible (p == consolePage);
    timerCallback();
}

void DeskTwinEditor::timerCallback()
{
    hue = std::fmod (hue + 0.002f, 1.0f);
    if (page == mixerPage) strips.setData (proc.getMixer());
    if (page == flowPage) flow.setData (proc.getMixer(), proc.getDesk().name, proc.getPatch(), proc.checkSetup());
    if (page == patchPage) patchBay.refresh();
    repaint();
}

void DeskTwinEditor::renameChannel (int ch)
{
    auto* w = new juce::AlertWindow ("Name channel " + juce::String (ch), "What's on this channel? (e.g. Kick In)", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", proc.getChannelName (ch));
    w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<DeskTwinEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w, ch] (int r)
    {
        if (r == 1 && safe != nullptr) safe->proc.setChannelName (ch, w->getTextEditorContents ("name"));
    }), true);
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

    // Input lamp: is audio arriving from the interface / track?
    const bool on = proc.receiving();
    auto lamp = title.removeFromRight (150.0f);
    auto dot = lamp.removeFromRight (12.0f).withSizeKeepingCentre (10.0f, 10.0f);
    if (on) { g.setColour (green.withAlpha (0.35f)); g.fillEllipse (dot.expanded (4.0f)); }
    g.setColour (on ? green : grey); g.fillEllipse (dot);
    g.setColour (dim); g.setFont (juce::FontOptions (12.0f));
    g.drawText (on ? juce::String (proc.getNumInputs()) + " INPUTS LIVE" : "NO AUDIO", lamp.withTrimmedRight (6.0f), juce::Justification::centredRight);

    auto body = inner.withTrimmedTop (6.0f);
    if (page == mixerPage)
    {
        const auto& d = proc.getDesk();
        g.setColour (dim); g.setFont (juce::FontOptions (13.0f));
        g.drawText ((d.isSet() ? d.name + juce::String (juce::CharPointer_UTF8 ("  \xc2\xb7  ")) + juce::String (d.ch) + " channels" : juce::String ("No console chosen yet"))
                        + juce::String (juce::CharPointer_UTF8 ("  \xc2\xb7  ")) + juce::String (strips.inUseCount()) + " in use" + juce::String (juce::CharPointer_UTF8 ("  \xc2\xb7  ")) + "click a name to rename"
                        + [this] { int n = 0; for (auto& i : proc.checkSetup()) n += i.level > 0 ? 1 : 0;
                                   return n > 0 ? juce::String (juce::CharPointer_UTF8 ("  \xc2\xb7  ")) + juce::String (n) + " setup issue" + (n > 1 ? "s" : "") + ": see SIGNAL FLOW" : juce::String(); }(),
                    body.removeFromTop (22.0f), juce::Justification::centredLeft);
    }
    else if (page == flowPage)
    {
        g.setColour (dim); g.setFont (juce::FontOptions (13.0f));
        g.drawText ("Live: follows your signal from left to right on every channel in use. Play or talk into each source to check it.",
                    body.removeFromTop (22.0f), juce::Justification::centredLeft);
    }
    else if (page == inputPage) paintInputPage (g, body);
    else if (page == consolePage) paintConsolePage (g, body);
    else
    {
        g.setColour (dim); g.setFont (juce::FontOptions (13.0f));
        g.drawText ("Map your patch bay once and Signal Flow names the exact jack and interface input to check. Saved with your session.",
                    body.removeFromTop (22.0f), juce::Justification::centredLeft);
    }
}

void DeskTwinEditor::paintInputPage (juce::Graphics& g, juce::Rectangle<float> page)
{
    const bool iface = proc.getSource() == DeskTwin::interfaceSource;
    g.setColour (ink); g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("Where should DeskTwin listen?", page.removeFromTop (30.0f), juce::Justification::centredLeft);
    page.removeFromTop (46.0f);   // the two buttons
    auto status = page.removeFromTop (26.0f);
    g.setColour (proc.receiving() ? green : amberWarn); g.fillEllipse (status.removeFromLeft (12.0f).withSizeKeepingCentre (10.0f, 10.0f));
    g.setColour (ink); g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawFittedText (proc.getInputStatus(), status.withTrimmedLeft (8.0f).toNearestInt(), juce::Justification::centredLeft, 2);
    g.setColour (dim); g.setFont (juce::FontOptions (13.5f));
    if (iface)
        g.drawFittedText ("DeskTwin opens your interface's inputs alongside your DAW. Pick the interface your console feeds. On Windows use \"Windows Audio\"; it can share the interface with your DAW.",
                          page.removeFromTop (38.0f).toNearestInt(), juce::Justification::topLeft, 2);
    else
        g.drawFittedText ("Make this DeskTwin's track as wide as your console (REAPER: up to 64 channels; Pro Tools: up to 16) and route your interface inputs into it in order: "
                          "input 1 to channel 1, input 2 to channel 2, and so on. Every channel of the track is metered. Use this if your DAW keeps the interface to itself, as Pro Tools often does.",
                          page.removeFromTop (80.0f).toNearestInt(), juce::Justification::topLeft, 4);
}

void DeskTwinEditor::paintConsolePage (juce::Graphics& g, juce::Rectangle<float> page)
{
    const auto& d = proc.getDesk();
    g.setColour (ink); g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText (d.isSet() ? "Your console: " + d.name + " (" + juce::String (d.ch) + " channels)" : juce::String ("Which mixer are you connecting to?"),
                page.removeFromTop (30.0f), juce::Justification::centredLeft);
    g.setColour (dim); g.setFont (juce::FontOptions (13.5f));
    g.drawFittedText ("Pick your model and frame size, or enter any channel count. You can switch it any time.",
                      page.removeFromTop (40.0f).toNearestInt(), juce::Justification::topLeft, 2);
    g.setColour (dim); g.setFont (juce::FontOptions (12.0f));
    g.drawText ("MAKER", juce::Rectangle<float> (page.getX(), page.getY() + 8.0f, 200.0f, 14.0f), juce::Justification::left);
    g.drawText ("MODEL", juce::Rectangle<float> (page.getX() + 260.0f, page.getY() + 8.0f, 200.0f, 14.0f), juce::Justification::left);
    g.drawText ("FRAME SIZE", juce::Rectangle<float> (page.getX() + 520.0f, page.getY() + 8.0f, 200.0f, 14.0f), juce::Justification::left);
    g.drawText ("OR ANY OTHER DESK: CHANNELS", juce::Rectangle<float> (page.getX(), page.getY() + 128.0f, 300.0f, 14.0f), juce::Justification::left);
}

void DeskTwinEditor::resized()
{
    proc.uiWidth = getWidth(); proc.uiHeight = getHeight();
    const auto face = faceArea().toNearestInt();
    auto top = face.reduced (22, 14).removeFromTop (30);
    auto tabRow = top.withSizeKeepingCentre (560, 28);
    const int tw[numTabs] { 92, 122, 104, 94, 112 };
    for (int i = 0; i < numTabs; ++i) { tabs[i].setBounds (tabRow.removeFromLeft (tw[i])); tabRow.removeFromLeft (6); }

    const auto body = face.reduced (18, 0).withTrimmedTop (14 + 30 + 6 + 22).withTrimmedBottom (16);
    mixView.setBounds (body);
    strips.setSize (juce::jmax (mixView.getWidth(), strips.getWidth()), mixView.getHeight() - 10);
    flowViewport.setBounds (body);
    patchBay.setBounds (body);
    flow.setSize (flowViewport.getWidth() - 10, juce::jmax (flow.getHeight(), flowViewport.getHeight()));

    const int ix = face.getX() + 22, iy = face.getY() + 14 + 30 + 6 + 30 + 8;
    useInterface.setBounds (ix, iy, 220, 36);
    useTrack.setBounds (ix + 232, iy, 240, 36);
    deviceSelector.setBounds (ix - 30, iy + 108, 640, face.getBottom() - (iy + 108) - 12);

    const int cx = face.getX() + 22, cy = face.getY() + 14 + 30 + 6 + 30 + 40 + 26;
    maker.setBounds (cx, cy, 240, 32);
    model.setBounds (cx + 260, cy, 240, 32);
    size.setBounds (cx + 520, cy, 160, 32);
    useConsole.setBounds (cx + 520, cy + 46, 200, 34);
    customCh.setBounds (cx, cy + 140, 160, 32);
    useCustom.setBounds (cx + 180, cy + 140, 200, 34);
}
