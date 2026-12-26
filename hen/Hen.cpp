#include "../common/Panel.h"
#include "HenDsp.h"
#include "Lettering.h"
#include <HenArt.h>

using namespace pedal;
namespace
{
const juce::Colour metal { 0xffa9aaa6 }, gun { 0xff5d6164 }, ink { 0xff171819 }, cream { 0xfff1ead2 }, mint { 0xffc3cdbf }, green { 0xff2f9a5c }, glow { 0xff9dffb0 }, chrome { 0xffd9dcdd };
juce::Font old (float h) { static auto t = face (PedalFonts::IMFellEnglishSC_ttf, PedalFonts::IMFellEnglishSC_ttfSize); return juce::Font (juce::FontOptions (t).withHeight (h)); }

// what the transistor rests at, straight from the circuit
double restingVolts (float energy, int heat, int before) { static hen::Circuit c; c.prepare (48000.0); c.set ({ energy, 0.5, 0.5, (double) heat, (double) before }); c.reset(); return c.collector(); }

// a 1930s panel meter with the volts at the transistor
class Meter final : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit Meter (std::function<double()> f) : volts (std::move (f)) { setInterceptsMouseClicks (true, false); startTimerHz (20); }
    void jump() { shown = volts(); repaint(); }
    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat().reduced (3); const auto c = b.getCentre(); const float r = b.getWidth() * 0.5f;
        g.setColour (ink.withAlpha (0.45f)); g.fillEllipse (b.translated (2, 3));
        g.setGradientFill (juce::ColourGradient (gun.brighter (0.5f), b.getX(), b.getY(), ink, b.getRight(), b.getBottom(), false)); g.fillEllipse (b);
        for (int i = 0; i < 3; ++i) { const auto s = turned (c, 0.52f + 2.094f * (float) i, r * 0.9f); g.setColour (chrome); g.fillEllipse (s.x - 3, s.y - 3, 6, 6); g.setColour (ink); g.drawLine (s.x - 2, s.y + 1.5f, s.x + 2, s.y - 1.5f, 1.2f); }
        const float f = r * 0.8f; juce::Path dial; dial.addEllipse (c.x - f, c.y - f, f * 2, f * 2); g.setColour (cream); g.fillPath (dial); g.setColour (ink); g.strokePath (dial, juce::PathStrokeType (1.6f));
        const P o (c.x, c.y + f * 0.42f); const float len = f * 1.12f;
        { juce::Path good; const float a0 = at (4.0), a1 = at (7.6); good.addCentredArc (o.x, o.y, len * 0.93f, len * 0.93f, 0, a0, a1, true); g.setColour (green); g.strokePath (good, juce::PathStrokeType (5.0f)); }
        { juce::Path arc; arc.addCentredArc (o.x, o.y, len, len, 0, at (0), at (9), true); g.setColour (ink); g.strokePath (arc, juce::PathStrokeType (1.3f)); }
        for (int v = 0; v <= 9; ++v) { const bool big = v % 3 == 0; g.setColour (ink); g.drawLine ({ turned (o, at (v), len), turned (o, at (v), len - (big ? 9.0f : 5.0f)) }, big ? 1.8f : 1.0f); if (big) { const auto t = turned (o, at (v), len - 17.0f); g.setFont (labelBold (13)); g.drawText (juce::String (v), Box (t.x - 9, t.y - 7, 18, 14), juce::Justification::centred, false); } }
        g.setFont (old (16)); g.drawText ("Volts", Box (c.x - 30, c.y + f * 0.46f, 60, 17), juce::Justification::centred, false);
        g.setColour (ink); g.drawLine ({ o, turned (o, at (shown), len * 0.95f) }, 1.8f); g.fillEllipse (o.x - 4.5f, o.y - 4.5f, 9, 9);
    }
private:
    static float at (double v) { return (float) (v / 9.0 * 2.0 - 1.0) * 0.86f; }
    void timerCallback() override { const double want = volts(); if (std::abs (want - shown) < 0.004) return; shown += (want - shown) * 0.35; repaint(); }
    std::function<double()> volts; double shown = 0.0;
};

class HenPanel final : public Panel
{
public:
    explicit HenPanel (Processor& p) : Panel (p, 900, 600, { cream, ink, green }),
        meter ([this] { const float e = get ("drive"); const int h = juce::roundToInt (get ("voice")), b = juce::roundToInt (get ("second")); if (std::abs (e - was) > 0.001f || h != wasHeat) { was = e; wasHeat = h; rest = restingVolts (e * 0.1f, h, b); } return rest; })
    {
        body = juce::ImageCache::getFromMemory (HenArt::henink_png, HenArt::henink_pngSize);
        title = juce::Drawable::parseSVGPath (hen::titlePath); signature = juce::Drawable::parseSVGPath (hen::signaturePath);
        back.setBufferedToImage (true);                          // the hen is a big picture, and only the eye moves
        picture.setBounds (119, 103, 200, 200); presets->setBounds (446, 18, 434, 32);
        for (int i = 0; i < 4; ++i) knobs[i].draw = [i] (juce::Graphics& g, const Knob& k, P c, float r, float angle)
        {
            // the pedal's own knobs: cream, ten scallops, a black line, and a pale green skirt below
            const bool small = i == 3;
            for (int n = 0; n <= 10; ++n) { const float a = ((float) n / 5.0f - 1.0f) * Knob::sweep; g.setColour (ink.withAlpha (a <= angle + 0.01f ? 0.95f : 0.45f)); g.drawLine ({ turned (c, a, r + 6), turned (c, a, r + (n % 5 == 0 ? 14.0f : 10.0f)) }, n % 5 == 0 ? 2.4f : 1.5f); }
            auto scallop = [&] (P m, float q) { juce::Path s; for (int n = 0; n <= 120; ++n) { const float a = juce::MathConstants<float>::twoPi * (float) n / 120.0f, w = q * (0.955f + 0.045f * std::sqrt (std::abs (std::sin (a * 5.0f))) * 1.0f); const auto d = turned (m, a + angle, w); if (n) s.lineTo (d); else s.startNewSubPath (d); } s.closeSubPath(); return s; };
            g.setColour (ink.withAlpha (0.35f)); g.fillEllipse (c.x - r + 4, c.y - r + 7, r * 2, r * 2);
            const auto skirt = scallop (c.translated (0, r * 0.06f), r); g.setGradientFill (juce::ColourGradient (mint, c.x - r, c.y, mint.darker (0.45f), c.x + r, c.y + r, false)); g.fillPath (skirt); g.setColour (ink); g.strokePath (skirt, juce::PathStrokeType (small ? 1.3f : 1.8f));
            const auto cap = scallop (c.translated (0, -r * 0.04f), r * 0.88f); g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffffbea), c.x - r * 0.5f, c.y - r * 0.8f, cream.darker (0.1f), c.x + r * 0.6f, c.y + r * 0.8f, false)); g.fillPath (cap); g.setColour (ink.withAlpha (0.55f)); g.strokePath (cap, juce::PathStrokeType (1.0f));
            const auto m = c.translated (0, -r * 0.04f); g.setColour (ink); g.drawLine ({ turned (m, angle, r * 0.12f), turned (m, angle, r * 0.8f) }, small ? 2.6f : 3.6f);
            auto w = k.words(); g.setColour (ink); g.setFont (old (small ? 22.0f : 31.0f)); g.drawText (k.getName(), w.removeFromTop (small ? 22.0f : 30.0f), juce::Justification::centred, false);
            g.setFont (label (16.0f)); g.setColour (ink.withAlpha (k.over || k.hasKeyboardFocus (false) ? 1.0f : 0.82f)); g.drawText (const_cast<Knob&> (k).getTextFromValue (k.getValue()), w.removeFromTop (18), juce::Justification::centred, false);
        };
        // on the pedal: Tone, Energy, Volume
        knobs[1].place (516, 238, 50); knobs[0].place (663, 238, 50); knobs[2].place (810, 238, 50); knobs[3].place (836, 446, 27);
        meter.setBounds (318, 440, 134, 134); meter.setTooltip ("The volts the transistor rests at. Energy sets them, and heat pulls them down"); meter.setHelpText ("Volts at the transistor"); content.addAndMakeVisible (meter);
        auto tag = [] (juce::Graphics& g, Box b, const juce::String& t, bool lit, bool over)       // stamped tin tags
        {
            b = b.reduced (1.5f); juce::Path k; const float n = 7; k.startNewSubPath (b.getX() + n, b.getY()); k.lineTo (b.getRight() - n, b.getY()); k.lineTo (b.getRight(), b.getY() + n); k.lineTo (b.getRight(), b.getBottom() - n); k.lineTo (b.getRight() - n, b.getBottom()); k.lineTo (b.getX() + n, b.getBottom()); k.lineTo (b.getX(), b.getBottom() - n); k.lineTo (b.getX(), b.getY() + n); k.closeSubPath();
            g.setColour (lit ? ink : metal.brighter (over ? 0.55f : 0.3f)); g.fillPath (k); g.setColour (ink); g.strokePath (k, juce::PathStrokeType (1.6f)); g.setColour (lit ? cream : ink); g.setFont (old (20)); g.drawText (t, b.translated (0, -1), juce::Justification::centred, false);
        };
        for (int i = 0; i < voices.size(); ++i) { voices[i]->setBounds (482 + i * 92, 430, 86, 32); voices[i]->draw = tag; }
        for (int i = 0; i < seconds.size(); ++i) { seconds[i]->setBounds (482 + i * 138, 500, 132, 32); seconds[i]->draw = tag; }
        on.setBounds (165, 351, 116, 116);                       // the footswitch, where it is on the pedal
        on.draw = [] (juce::Graphics& g, Box b, const juce::String&, bool lit, bool over)
        {
            const auto c = b.getCentre(); auto disc = [&] (float r, juce::Colour a, juce::Colour z) { g.setGradientFill (juce::ColourGradient (a, c.x - r * 0.7f, c.y - r * 0.7f, z, c.x + r * 0.7f, c.y + r * 0.7f, false)); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2); g.setColour (ink); g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 1.5f); };
            g.setColour (ink.withAlpha (0.5f)); g.fillEllipse (c.x - 51, c.y - 48, 106, 106); disc (52, cream, cream.darker (0.25f));
            juce::Path nut; nut.addPolygon (c, 6, 42, 0.26f); g.setGradientFill (juce::ColourGradient (chrome.brighter (0.6f), c.x - 30, c.y - 30, gun, c.x + 34, c.y + 34, false)); g.fillPath (nut); g.setColour (ink); g.strokePath (nut, juce::PathStrokeType (1.5f));
            disc (32, gun, chrome); const float r = lit ? 26.0f : 27.5f; disc (r, over ? juce::Colours::white : chrome.brighter (0.5f), gun.brighter (0.15f)); disc (r * 0.78f, gun.brighter (0.55f), chrome.brighter (0.3f));
        };
        on.setTitle ("On"); meter.jump(); open();
    }
private:
    void drawBack (juce::Graphics& g) override
    {
        // bare cast metal, like the box: a rough grain, worn lighter along the edges
        g.setGradientFill (juce::ColourGradient (metal.brighter (0.22f), 0, 0, metal.darker (0.16f), 900, 600, false)); g.fillAll();
        juce::Random rng (17); for (int i = 0; i < 7000; ++i) { const float x = rng.nextFloat() * 900, y = rng.nextFloat() * 600, s = 0.6f + rng.nextFloat() * 1.8f; g.setColour ((i % 2 ? juce::Colours::white : ink).withAlpha (0.05f + 0.06f * rng.nextFloat())); g.fillEllipse (x, y, s * 1.6f, s); }
        g.setColour (ink); g.setImageResamplingQuality (juce::Graphics::highResamplingQuality); g.drawImage (body, Box (0, 0, 430.4f, 600), juce::RectanglePlacement::stretchToFit, false);
        g.setColour (ink); g.fillPath (title, juce::AffineTransform::scale (0.1f, -0.1f).translated (0, 870).scaled (0.0985f).translated (446, 62));
        g.fillPath (signature, juce::AffineTransform::scale (0.1f, -0.1f).translated (0, 660).scaled (0.078f).translated (800, 536));
        g.setFont (old (21)); g.drawText ("Germanium", Box (482, 404, 276, 24), juce::Justification::centredLeft, false); g.drawText ("Plugged Into", Box (482, 474, 276, 24), juce::Justification::centredLeft, false);
        drawMaker (g, 482, 554, 24, ink);
        g.setColour (ink); g.drawRect (Box (0, 0, 900, 600), 3.0f);
    }
    void drawPicture (juce::Graphics& g) override
    {
        // the eye is the pedal's green lamp, and it brightens as you dig in
        const bool lit = get ("bypass") < 0.5f; const P c (100, 100); const float a = lit ? 0.35f + 0.65f * swell : 0.0f;
        if (lit) { const float r = 58 + 38 * swell; juce::ColourGradient h (glow.withAlpha (0.55f * a), c.x, c.y, glow.withAlpha (0.0f), c.x + r, c.y, true); g.setGradientFill (h); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2); }
        g.setGradientFill (juce::ColourGradient (chrome.brighter (0.4f), c.x - 20, c.y - 20, gun.darker (0.3f), c.x + 20, c.y + 20, false)); g.fillEllipse (c.x - 30, c.y - 30, 60, 60); g.setColour (ink); g.drawEllipse (c.x - 30, c.y - 30, 60, 60, 1.6f); g.fillEllipse (c.x - 24, c.y - 24, 48, 48);
        const auto core = juce::Colour (0xff1c4a30).interpolatedWith (glow, a), rim = juce::Colour (0xff0d2417).interpolatedWith (green, juce::jmin (1.0f, a * 1.6f));
        juce::ColourGradient l (core, c.x - 3, c.y - 3, rim, c.x + 18, c.y + 12, true); g.setGradientFill (l); g.fillEllipse (c.x - 20, c.y - 20, 40, 40); g.setColour (juce::Colours::white.withAlpha (0.75f)); g.fillEllipse (c.x - 11, c.y - 13, 9, 7);
    }
    juce::Image body; juce::Path title, signature; float was = -1.0f; int wasHeat = -1; double rest = 7.0; Meter meter;
};
}

juce::AudioProcessorEditor* pedal::Processor::createEditor() { return umberfield::withBookends (new HenPanel (*this), apvts); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ProcessorFor<hen::Circuit> (Spec { "Free Range Hen", "Germanium treble booster",
        { "Energy", "Tone", "Volume" }, { "The volts the transistor lives on. High is open and lively. Turned down it chokes and sputters like a dying battery", "Blends the small capacitor into the big one: thin and cutting to the left, thick and heavy to the right. The sweet spot is 10 to 2 o'clock", "How hard it hits what comes next. The pedal is happiest from 10 to 1 o'clock" },
        "Germanium", { "Cold", "Room", "Hot" }, "Germanium changes with the weather. Cold is tighter and cleaner, Room is as built, Hot is leaky, thick and closer to choking",
        { { "Free Range", 8, 5, 5.0f, 1 }, { "London Thin", 8, 1, 5.3f, 1 }, { "Birmingham Heavy", 8, 10, 2.8f, 1 }, { "Ten O'Clock", 8, 3.5f, 5.0f, 1 }, { "Two O'Clock", 8, 6.5f, 5.0f, 1 }, { "Dying Battery", 4.4f, 5, 5.0f, 1 }, { "Cold Morning", 8, 5, 5.0f, 0 }, { "Hot Stage", 8, 5, 5.0f, 2 }, { "Push the Amp", 9, 4, 8.0f, 1 } },
        "Plugged Into", { "Guitar", "Another Pedal" }, "The Hen loads a guitar's pickup, and that is part of its sound. Pick Guitar for a guitar recorded straight in, and Another Pedal when something else comes before it" });
}
