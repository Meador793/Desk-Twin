#include "PluginEditor.h"

namespace
{
    const juce::Colour ink (0xffeef0f3), dim (0xff9aa0aa), green (0xff3ddc6a), red (0xffff3b30), lcd (0xff0c1418), lcdText (0xff7ff7e0);
    constexpr int W = 380, H = 270, cheek = 26;
}

// ---------- knob ----------
void SilverKnobLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&)
{
    const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float a = start + pos * (end - start);

    // Coloured value arc around the knob.
    juce::Path track; track.addCentredArc (c.x, c.y, r, r, 0.0f, start, end, true);
    g.setColour (juce::Colour (0xff1a1c22)); g.strokePath (track, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path val; val.addCentredArc (c.x, c.y, r, r, 0.0f, start, a, true);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff27e1c1), c.x - r, c.y + r, juce::Colour (0xffb06cff), c.x + r, c.y - r, false));
    g.strokePath (val, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Shadow, knurled skirt, then the brushed silver cap.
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
    for (float rr = cr * 0.25f; rr < cr; rr += 2.5f) g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 0.6f); // brushed rings

    // Pointer.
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

// ---------- editor ----------
juce::Colour DeskTwinLinkEditor::meterColour (bool clipping) { return clipping ? red : green; }

DeskTwinLinkEditor::DeskTwinLinkEditor (DeskTwinLink& p)
    : AudioProcessorEditor (p), proc (p), attach (*p.deskChannel, channel)
{
    channel.setLookAndFeel (&look);
    channel.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    channel.textFromValueFunction = [] (double v) { return v < 0.5 ? juce::String ("Auto") : "Ch " + juce::String ((int) v); };
    channel.valueFromTextFunction = [] (const juce::String& t) { return (double) t.retainCharacters ("0123456789").getIntValue(); };
    channel.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 22);
    channel.setTooltip ("Desk channel this track comes from. Auto lets DeskTwin choose.");
    addAndMakeVisible (channel);
    setSize (W, H);
    startTimerHz (30);
}

DeskTwinLinkEditor::~DeskTwinLinkEditor()
{
    stopTimer();
    channel.setLookAndFeel (nullptr);
}

void DeskTwinLinkEditor::timerCallback()
{
    const auto now = juce::Time::getMillisecondCounter();
    const float pk = proc.getLastPeakDb();
    shown = juce::jmax (pk, shown - 1.2f);                       // smooth fall
    if (pk >= hold || now - holdAt > 1500) { hold = pk; holdAt = now; }
    if (pk > -0.5f) clipAt = now;                                 // clip lamp holds for 1.5 s
    hue = std::fmod (hue + 0.002f, 1.0f);
    repaint();
}

void DeskTwinLinkEditor::paintWood (juce::Graphics& g, juce::Rectangle<float> r, int seed) const
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff7a4a26), r.getX(), r.getY(), juce::Colour (0xff3e2210), r.getRight(), r.getBottom(), false));
    g.fillRect (r);
    juce::Random rnd (seed);
    for (int i = 0; i < 26; ++i)                                  // wavy grain lines
    {
        juce::Path grain;
        const float x0 = r.getX() + rnd.nextFloat() * r.getWidth(), amp = 1.0f + rnd.nextFloat() * 2.5f, ph = rnd.nextFloat() * 6.0f;
        grain.startNewSubPath (x0, r.getY());
        for (float yy = r.getY(); yy <= r.getBottom(); yy += 6.0f) grain.lineTo (x0 + amp * std::sin (yy * 0.05f + ph), yy);
        g.setColour (juce::Colour (rnd.nextBool() ? 0x33000000u : 0x22ffd9a0u));
        g.strokePath (grain, juce::PathStrokeType (0.5f + rnd.nextFloat()));
    }
    g.setGradientFill (juce::ColourGradient (juce::Colour (0x44ffffff), r.getX(), r.getY(), juce::Colour (0x00ffffff), r.getX() + r.getWidth() * 0.6f, r.getY(), false));
    g.fillRect (r);                                               // varnish sheen
}

void DeskTwinLinkEditor::paint (juce::Graphics& g)
{
    const auto all = getLocalBounds().toFloat();
    paintWood (g, all.withWidth ((float) cheek), 7);
    paintWood (g, all.withLeft (all.getRight() - cheek), 11);

    // Glowing colour frame that slowly drifts through hues.
    auto face = all.reduced ((float) cheek, 0.0f).reduced (4.0f, 6.0f);
    const auto c1 = juce::Colour::fromHSV (hue, 0.75f, 1.0f, 1.0f), c2 = juce::Colour::fromHSV (std::fmod (hue + 0.35f, 1.0f), 0.75f, 1.0f, 1.0f);
    for (int i = 6; i >= 1; --i)
    {
        g.setGradientFill (juce::ColourGradient (c1.withAlpha (0.06f * (float) i), face.getX(), face.getY(), c2.withAlpha (0.06f * (float) i), face.getRight(), face.getBottom(), false));
        g.drawRoundedRectangle (face.expanded ((float) i), 9.0f, 2.0f);
    }

    // Brushed dark-metal faceplate.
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

    // Screws in the corners.
    for (auto pt : { face.getTopLeft() + juce::Point<float> (10, 10), face.getTopRight() + juce::Point<float> (-10, 10),
                     face.getBottomLeft() + juce::Point<float> (10, -10), face.getBottomRight() + juce::Point<float> (-10, -10) })
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe3e6ea), pt.x - 3, pt.y - 3, juce::Colour (0xff6c727b), pt.x + 3, pt.y + 3, false));
        g.fillEllipse (pt.x - 4, pt.y - 4, 8, 8);
        g.setColour (juce::Colour (0x99000000)); g.drawLine (pt.x - 2.5f, pt.y + 1, pt.x + 2.5f, pt.y - 1, 1.0f);
    }

    auto inner = face.reduced (22.0f, 16.0f);

    // Title, engraved.
    auto title = inner.removeFromTop (26.0f);
    g.setFont (juce::FontOptions (21.0f, juce::Font::bold));
    g.setColour (juce::Colour (0x88000000)); g.drawText ("DeskTwin Link", title.translated (0, 1), juce::Justification::left);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffd27a), title.getX(), 0, juce::Colour (0xfff2a33a), title.getX() + 160, 0, false));
    g.drawText ("DeskTwin Link", title, juce::Justification::left);

    // Status lamp.
    const bool seen = proc.appSeen();
    auto lamp = title.removeFromRight (150.0f);
    const auto lampCol = seen ? green : juce::Colour (0xff5c6068);
    auto dot = lamp.removeFromRight (12.0f).withSizeKeepingCentre (10.0f, 10.0f);
    if (seen) { g.setColour (lampCol.withAlpha (0.35f)); g.fillEllipse (dot.expanded (4.0f)); }
    g.setColour (lampCol); g.fillEllipse (dot);
    g.setColour (dim); g.setFont (juce::FontOptions (12.0f));
    g.drawText (seen ? "LINKED" : "OPEN DESKTWIN", lamp.withTrimmedRight (6.0f), juce::Justification::right);

    inner.removeFromTop (8.0f);

    // Backlit scribble strip with the DAW track name.
    auto strip = inner.removeFromTop (34.0f).withTrimmedRight (54.0f);
    g.setColour (lcd); g.fillRoundedRectangle (strip, 5.0f);
    g.setColour (lcdText.withAlpha (0.25f)); g.drawRoundedRectangle (strip, 5.0f, 1.0f);
    const auto name = proc.getTrackName();
    g.setColour (name.isEmpty() ? lcdText.withAlpha (0.45f) : lcdText);
    g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 16.0f, juce::Font::bold));
    g.drawText (name.isEmpty() ? "NO TRACK NAME FROM HOST" : name.toUpperCase(), strip.reduced (10.0f, 0.0f), juce::Justification::centredLeft, true);

    // Knob caption.
    g.setColour (dim); g.setFont (juce::FontOptions (12.0f));
    g.drawText ("DESK CHANNEL", juce::Rectangle<float> (face.getX() + 22.0f, face.getY() + 102.0f, 150.0f, 16.0f), juce::Justification::centred);

    // Vertical LED meter on the right: green, red when clipping.
    auto meter = juce::Rectangle<float> (face.getRight() - 58.0f, face.getY() + 52.0f, 26.0f, face.getHeight() - 74.0f);
    g.setColour (juce::Colour (0xff0d0e11)); g.fillRoundedRectangle (meter.expanded (4.0f), 5.0f);
    const bool clipping = juce::Time::getMillisecondCounter() - clipAt < 1500;
    const auto col = meterColour (clipping);
    const int segs = 24;
    const float segH = meter.getHeight() / (float) segs;
    const float lit = juce::jlimit (0.0f, 1.0f, (shown + 60.0f) / 60.0f) * (float) segs;
    for (int i = 0; i < segs; ++i)
    {
        auto s = juce::Rectangle<float> (meter.getX(), meter.getBottom() - (float) (i + 1) * segH, meter.getWidth(), segH).reduced (0.0f, 1.0f);
        const bool on = (float) i < lit;
        g.setColour (on ? col : col.withAlpha (0.12f));
        g.fillRoundedRectangle (s, 1.5f);
        if (on) { g.setColour (col.withAlpha (0.25f)); g.fillRoundedRectangle (s.expanded (2.0f, 0.5f), 2.0f); }
    }
    const float hy = meter.getBottom() - juce::jlimit (0.0f, 1.0f, (hold + 60.0f) / 60.0f) * meter.getHeight();
    if (hold > -60.0f) { g.setColour (juce::Colours::white.withAlpha (0.9f)); g.fillRect (meter.getX(), hy - 1.0f, meter.getWidth(), 2.0f); }

    // Clip lamp and peak readout under the meter.
    auto clipLamp = juce::Rectangle<float> (meter.getX(), face.getY() + 34.0f, meter.getWidth(), 10.0f);
    g.setColour (clipping ? red : red.withAlpha (0.15f)); g.fillRoundedRectangle (clipLamp, 3.0f);
    g.setColour (dim); g.setFont (juce::FontOptions (11.0f));
    g.drawText (hold > -60.0f ? juce::String (hold, 1) : juce::String ("-inf"), juce::Rectangle<float> (meter.getX() - 14.0f, meter.getBottom() + 4.0f, 54.0f, 14.0f), juce::Justification::centred);
}

void DeskTwinLinkEditor::resized()
{
    channel.setBounds (cheek + 4 + 22 + 10, 122, 130, 128);
}
