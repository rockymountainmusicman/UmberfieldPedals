#include "../common/Panel.h"
#include "StrongmanDsp.h"

using namespace pedal;
namespace
{
const juce::Colour paper { 0xfff0dfb8 }, ink { 0xff1d1715 }, red { 0xffb23326 }, mustard { 0xffdca23a }, navy { 0xff22384e }, skin { 0xffe6b388 }, iron { 0xff4b4f54 }, hide { 0xffd99b45 };
juce::Font poster (float h) { static auto t = face (PedalFonts::LimelightRegular_ttf, PedalFonts::LimelightRegular_ttfSize); return juce::Font (juce::FontOptions (t).withHeight (h)); }
const juce::PathStrokeType line (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
void shape (juce::Graphics& g, const juce::Path& p, juce::Colour c, float shade = 0.0f) { g.setColour (c); g.fillPath (p); if (shade > 0.0f) { g.setColour (ink.withAlpha (0.6f)); hatch (g, p, 5.0f, shade, 1.0f, 0.45f); } g.setColour (ink); g.strokePath (p, line); }

// a limb that is thick in the middle: an upper arm or a forearm
juce::Path limb (P a, P b, float wa, float mid, float wb)
{
    const auto d = b - a; const float l = juce::jmax (1.0f, d.getDistanceFromOrigin()); const P n (-d.y / l, d.x / l), m = a + d * 0.42f; juce::Path p;
    p.startNewSubPath (a + n * wa); p.quadraticTo (m + n * mid, b + n * wb); p.lineTo (b - n * wb); p.quadraticTo (m - n * mid, a - n * wa); p.closeSubPath(); return p;
}

// The strongman from the waist up, in a 400 x 480 box, with the bar bent by as much as you play. 0 is straight, 1 a horseshoe
void figure (juce::Graphics& g, float bend, float shake)
{
    const float cx = 200, lift = 5.0f * bend;
    juce::Path legs; legs.startNewSubPath (150, 330); legs.lineTo (250, 330); legs.lineTo (266, 480); legs.lineTo (212, 480); legs.lineTo (200, 392); legs.lineTo (188, 480); legs.lineTo (134, 480); legs.closeSubPath(); shape (g, legs, red, 0.62f);
    juce::Path body; body.startNewSubPath (174, 134 - lift); body.lineTo (226, 134 - lift); body.quadraticTo (268, 140 - lift, 280, 168 - lift); body.quadraticTo (276, 240, 252, 290); body.lineTo (254, 346); body.quadraticTo (200, 360, 146, 346); body.lineTo (148, 290); body.quadraticTo (124, 240, 120, 168 - lift); body.quadraticTo (132, 140 - lift, 174, 134 - lift); body.closeSubPath(); shape (g, body, skin);
    // the leopard skin, over one shoulder
    juce::Path pelt; pelt.startNewSubPath (228, 134 - lift); pelt.lineTo (262, 143 - lift); pelt.quadraticTo (268, 200, 266, 248); pelt.quadraticTo (258, 272, 252, 290); pelt.lineTo (256, 356);
    for (int i = 0; i < 7; ++i) { const float x = 256 - 16.0f * (float) i; pelt.lineTo (x - 8, 376); pelt.lineTo (x - 16, 358); } pelt.lineTo (148, 290); pelt.quadraticTo (138, 268, 132, 244); pelt.quadraticTo (196, 220, 228, 134 - lift); pelt.closeSubPath(); shape (g, pelt, hide, 0.7f);
    { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (pelt); juce::Random rng (12); for (int row = 0; row < 11; ++row) for (int col = 0; col < 7; ++col) { const float x = 136 + 22.0f * (float) col + (row % 2 ? 11.0f : 0.0f) + rng.nextFloat() * 5, y = 146 + 21.0f * (float) row + rng.nextFloat() * 5, q = 4.5f + rng.nextFloat() * 2; juce::Path o; o.addCentredArc (x, y, q, q * 0.8f, rng.nextFloat() * 6, 0, 4.6f, true); g.setColour (ink); g.strokePath (o, juce::PathStrokeType (2.6f)); g.setColour (red.withAlpha (0.55f)); g.fillEllipse (x - 2, y - 2, 4, 4); } }
    juce::Path belt; belt.addRoundedRectangle (144.0f, 296.0f, 112.0f, 24.0f, 4.0f); shape (g, belt, ink.brighter (0.15f)); juce::Path buckle; buckle.addEllipse (182, 290, 36, 36); shape (g, buckle, mustard); g.setFont (poster (22)); g.setColour (ink); g.drawText ("U", Box (182, 290, 36, 35), juce::Justification::centred, false);
    g.setColour (ink); cutLine (g, { 140, 206 - lift }, { 186, 212 - lift }, 2.6f);
    // neck and head
    const auto up = [&] (float y) { return y - lift * 1.4f; };
    juce::Path neck; neck.startNewSubPath (176, up (102)); neck.lineTo (224, up (102)); neck.lineTo (232, 140 - lift); neck.quadraticTo (200, 154 - lift, 168, 140 - lift); neck.closeSubPath(); shape (g, neck, skin);
    for (float x : { 164.0f, 236.0f }) { juce::Path ear; ear.addEllipse (x - 7, up (68), 14, 22); shape (g, ear, skin); }
    juce::Path head; head.startNewSubPath (166, up (56)); head.quadraticTo (168, up (22), 200, up (20)); head.quadraticTo (232, up (22), 234, up (56)); head.lineTo (233, up (96)); head.quadraticTo (224, up (124), 200, up (125)); head.quadraticTo (176, up (124), 167, up (96)); head.closeSubPath();
    shape (g, head, skin.interpolatedWith (red.brighter (0.25f), 0.55f * bend));                       // goes red in the face
    juce::Path hair; hair.startNewSubPath (165, up (60)); hair.quadraticTo (164, up (17), 200, up (15)); hair.quadraticTo (236, up (17), 235, up (60)); hair.quadraticTo (230, up (38), 202, up (36)); hair.lineTo (200, up (28)); hair.lineTo (198, up (36)); hair.quadraticTo (170, up (38), 165, up (60)); hair.closeSubPath(); shape (g, hair, ink);
    g.setColour (ink); for (float s : { -1.0f, 1.0f })
    {
        cutLine (g, { cx + s * 7, up (62 + 4 * bend) }, { cx + s * 27, up (57 - 3 * bend) }, 4.0f);
        if (bend < 0.6f) { g.fillEllipse (cx + s * 16 - 3.4f, up (68), 6.8f, 8.0f * (1.0f - bend)); } else { cutLine (g, { cx + s * 9, up (73) }, { cx + s * 24, up (70) }, 2.4f); }   // eyes screwed shut
        juce::Path tash; tash.startNewSubPath (cx, up (94)); tash.cubicTo (cx + s * 14, up (86), cx + s * 24, up (106), cx + s * 40, up (88 - 6 * bend)); tash.quadraticTo (cx + s * 46, up (80 - 8 * bend), cx + s * 38, up (78 - 8 * bend)); tash.cubicTo (cx + s * 50, up (74 - 8 * bend), cx + s * 54, up (92), cx + s * 38, up (102)); tash.cubicTo (cx + s * 24, up (112), cx + s * 8, up (106), cx, up (99)); tash.closeSubPath(); g.fillPath (tash);
    }
    { juce::Path nose; nose.startNewSubPath (197, up (68)); nose.quadraticTo (190, up (86), 194, up (89)); nose.quadraticTo (200, up (92), 206, up (89)); g.strokePath (nose, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    if (bend > 0.5f) { g.setColour (juce::Colours::white); const Box teeth (190, up (107), 20, 7); g.fillRoundedRectangle (teeth, 3); g.setColour (ink); g.drawRoundedRectangle (teeth, 3, 1.6f); g.drawLine (200, teeth.getY(), 200, teeth.getBottom(), 1.2f); }
    // the bar: its middle goes up and its ends come down and in
    const float in = 92 - 12 * bend, handY = 236 + 34 * bend + shake, midY = 236 - 74 * bend + shake * 0.5f; const P lh (cx - in, handY), rh (cx + in, handY);
    const float tipX = 176 - 52 * bend, tipY = 236 + 92 * bend + shake; juce::Path bar; bar.startNewSubPath (cx - tipX, tipY); bar.cubicTo (cx - in * 0.92f, handY - 50 * bend, cx - in * 0.55f, midY, cx, midY); bar.cubicTo (cx + in * 0.55f, midY, cx + in * 0.92f, handY - 50 * bend, cx + tipX, tipY);
    // where the bar really passes the hands
    P grip[2]; { const float want = in; float at = 0, best = 1e9f, len = bar.getLength(); for (int i = 0; i <= 120; ++i) { const auto q = bar.getPointAlongPath (len * 0.5f * (float) i / 120.0f); if (std::abs (cx - q.x - want) < best) { best = std::abs (cx - q.x - want); at = len * 0.5f * (float) i / 120.0f; } } grip[0] = bar.getPointAlongPath (at); grip[1] = { 2 * cx - grip[0].x, grip[0].y }; }
    const auto round = [] (float w) { return juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::butt); };
    g.setColour (ink); g.strokePath (bar, round (21)); g.setColour (iron); g.strokePath (bar, round (15)); g.setColour (iron.brighter (0.9f)); g.strokePath (bar, round (3), juce::AffineTransform::translation (0, -4));
    for (int k = 0; k < 2; ++k)
    {
        const float s = k ? 1.0f : -1.0f; const P shoulder (cx + s * 74, 166 - lift), hand = grip[k], elbow (cx + s * (142 + 16 * bend), 288 - 34 * bend + shake * 0.5f), wrist = hand + (elbow - hand) * 0.16f;
        shape (g, limb (shoulder, elbow, 25, 37 + 9 * bend, 15), skin); shape (g, limb (elbow, wrist, 16, 25, 12), skin);
        juce::Path cap; cap.addEllipse (shoulder.x - 27, shoulder.y - 25, 54, 50); g.setColour (skin); g.fillPath (cap); { juce::Path arc; arc.addCentredArc (shoulder.x, shoulder.y, 27, 25, 0, s > 0 ? -0.7f : -2.2f, s > 0 ? 2.2f : 0.7f, true); g.setColour (ink); g.strokePath (arc, line); }
        juce::Path band; const auto w = hand + (elbow - hand) * 0.34f; band.addRoundedRectangle (-9.0f, -17.0f, 18.0f, 34.0f, 4.0f); shape (g, [&] { auto b = band; b.applyTransform (juce::AffineTransform::rotation (std::atan2 (elbow.y - hand.y, elbow.x - hand.x)).translated (w)); return b; }(), red);
        juce::Path fist; fist.addRoundedRectangle (hand.x - 17, hand.y - 17, 34.0f, 34.0f, 11.0f); shape (g, fist, skin); g.setColour (ink); for (float y : { -7.0f, 1.0f, 9.0f }) cutLine (g, { hand.x - 14 * s, hand.y + y }, { hand.x + 3 * s, hand.y + y }, 1.8f);
    }
    if (bend > 0.35f) { g.setColour (navy); const float q = (bend - 0.35f) * 1.5f; for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 3; ++i) cutLine (g, turned ({ cx, up (66) }, s * (0.62f + 0.33f * (float) i), 66), turned ({ cx, up (66) }, s * (0.62f + 0.33f * (float) i), 66 + 22 * q), 4.0f); }
}

class StrongmanPanel final : public Panel
{
public:
    explicit StrongmanPanel (Processor& p) : Panel (p, 900, 600, { paper, ink, red })
    {
        picture.setBounds (16, 104, 400, 480); presets->setBounds (446, 34, 424, 32);
        for (int i = 0; i < 4; ++i) knobs[i].draw = [i] (juce::Graphics& g, const Knob& k, P c, float r, float angle)
        {
            // a cast-iron weight plate, with its pounds in raised letters round the rim
            const bool small = i == 3;
            for (int n = 0; n <= 10; ++n) { const float a = ((float) n / 5.0f - 1.0f) * Knob::sweep; g.setColour (a <= angle + 0.01f ? red : ink.withAlpha (0.45f)); g.drawLine ({ turned (c, a, r + 5), turned (c, a, r + (n % 5 == 0 ? 15.0f : 11.0f)) }, n % 5 == 0 ? 3.0f : 2.0f); }
            g.setColour (ink.withAlpha (0.35f)); g.fillEllipse (c.x - r + 4, c.y - r + 6, r * 2, r * 2);
            auto disc = [&] (float q, juce::Colour a, juce::Colour z) { g.setGradientFill (juce::ColourGradient (a, c.x - q * 0.7f, c.y - q * 0.7f, z, c.x + q * 0.7f, c.y + q * 0.7f, false)); g.fillEllipse (c.x - q, c.y - q, q * 2, q * 2); g.setColour (ink); g.drawEllipse (c.x - q, c.y - q, q * 2, q * 2, small ? 1.6f : 2.2f); };
            disc (r, iron.brighter (0.55f), iron.darker (0.35f)); disc (r * 0.84f, iron.darker (0.25f), iron.brighter (0.15f));
            for (int n = 0; n < 5; ++n) { const auto h = turned (c, angle + 0.628f + 1.2566f * (float) n, r * 0.58f); const float q = r * 0.115f; g.setColour (ink); g.fillEllipse (h.x - q, h.y - q, q * 2, q * 2); }
            disc (r * 0.3f, mustard.brighter (0.3f), mustard.darker (0.3f)); g.setColour (ink); g.fillEllipse (c.x - r * 0.1f, c.y - r * 0.1f, r * 0.2f, r * 0.2f);
            g.setColour (ink); g.drawLine ({ turned (c, angle, r * 0.34f), turned (c, angle, r * 0.98f) }, small ? 6.5f : 9.0f); g.setColour (paper); g.drawLine ({ turned (c, angle, r * 0.38f), turned (c, angle, r * 0.94f) }, small ? 3.2f : 5.0f);
            auto w = k.words(); g.setColour (ink); g.setFont (poster (small ? 17.0f : 24.0f)); g.drawText (k.getName(), w.removeFromTop (small ? 21.0f : 27.0f), juce::Justification::centred, false);
            g.setFont (labelBold (16.0f)); g.setColour (ink.withAlpha (k.over || k.hasKeyboardFocus (false) ? 1.0f : 0.8f)); g.drawText (const_cast<Knob&> (k).getTextFromValue (k.getValue()), w.removeFromTop (18), juce::Justification::centred, false);
        };
        knobs[0].place (510, 218, 54); knobs[1].place (657, 218, 54); knobs[2].place (804, 218, 54); knobs[3].place (836, 424, 27);
        auto ticket = [] (juce::Graphics& g, Box b, const juce::String& t, bool lit, bool over)        // sideshow tickets, with a bite out of each end
        {
            b = b.reduced (2); juce::Path k; const float n = 6, m = b.getCentreY(); k.startNewSubPath (b.getX(), b.getY()); k.lineTo (b.getRight(), b.getY()); k.lineTo (b.getRight(), m - n); k.addCentredArc (b.getRight(), m, n, n, 0, 0, -juce::MathConstants<float>::pi); k.lineTo (b.getRight(), b.getBottom()); k.lineTo (b.getX(), b.getBottom()); k.lineTo (b.getX(), m + n); k.addCentredArc (b.getX(), m, n, n, 0, juce::MathConstants<float>::pi, 0); k.closeSubPath();
            g.setColour (lit ? red : paper.brighter (over ? 0.6f : 0.25f)); g.fillPath (k); g.setColour (ink); g.strokePath (k, juce::PathStrokeType (2.0f)); g.setColour (lit ? paper : ink); g.setFont (labelBold (16)); g.drawText (t, b, juce::Justification::centred, false);
        };
        // the transistors: a radio's selector, a bakelite pointer with a name at every stop. Turn it, or press a name
        const P hub (556, 446); selector.setName ("Transistors"); selector.setTitle ("Transistors"); selector.setTooltip (proc.spec.voiceHelp); selector.place (hub.x, hub.y, 33); content.addAndMakeVisible (selector);
        selector.draw = [this] (juce::Graphics& g, const Knob& k, P c, float r, float)
        {
            const P to = stop (juce::roundToInt (k.getValue())); const float angle = std::atan2 (to.x, -to.y);
            g.setColour (ink.withAlpha (0.35f)); g.fillEllipse (c.x - r + 3, c.y - r + 5, r * 2, r * 2); g.setColour (mustard); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2); g.setColour (ink); g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 2.2f);
            juce::Path beak; beak.startNewSubPath (0, -r * 1.12f); beak.quadraticTo (r * 0.2f, -r * 0.55f, r * 0.42f, 0); beak.quadraticTo (r * 0.46f, r * 0.62f, 0, r * 0.7f); beak.quadraticTo (-r * 0.46f, r * 0.62f, -r * 0.42f, 0); beak.quadraticTo (-r * 0.2f, -r * 0.55f, 0, -r * 1.12f); beak.closeSubPath();
            beak.applyTransform (juce::AffineTransform::rotation (angle).translated (c)); g.setColour (k.over || k.hasKeyboardFocus (false) ? ink.brighter (0.25f) : ink); g.fillPath (beak); g.setColour (paper); g.drawLine ({ turned (c, angle, r * 0.1f), turned (c, angle, r * 0.98f) }, 2.6f);
        };
        for (int i = 0; i < voices.size(); ++i)
        {
            const P tip = hub + stop (i); const bool left = tip.x < hub.x;
            voices[i]->setBounds (Box (left ? tip.x - 58 : tip.x - 4, tip.y - 11, 62, 21).toNearestInt());
            voices[i]->draw = [left] (juce::Graphics& g, Box b, const juce::String& t, bool lit, bool over)
            {
                const float w = juce::GlyphArrangement::getStringWidth (labelBold (16), t) + 10; const Box tag (left ? b.getRight() - 4 - w : b.getX() + 4, b.getY() + 1, w, b.getHeight() - 2);
                if (lit || over) { g.setColour (lit ? red : paper.brighter (0.6f)); g.fillRoundedRectangle (tag, 3); } g.setColour (lit ? paper : ink); g.setFont (labelBold (16)); g.drawText (t, tag, juce::Justification::centred, false);
            };
        }
        for (int i = 0; i < seconds.size(); ++i) { seconds[i]->setBounds (677, 386 + i * 42, 112, 37); seconds[i]->draw = ticket; }
        extra->setBounds (677, 474, 112, 26); extra->draw = [] (juce::Graphics& g, Box b, const juce::String& t, bool lit, bool over)
        {
            const Box lamp (b.getX() + 6, b.getCentreY() - 6, 12, 12); g.setColour (lit ? red : paper.darker (over ? 0.05f : 0.15f)); g.fillEllipse (lamp); g.setColour (ink); g.drawEllipse (lamp, 2.0f); g.setFont (labelBold (15)); g.drawText (t, b.withTrimmedLeft (24), juce::Justification::centredLeft, false);
        };
        on.setBounds (764, 532, 112, 46);
        on.draw = [] (juce::Graphics& g, Box b, const juce::String&, bool lit, bool over)              // a little dumbbell
        {
            const float m = b.getCentreY(); g.setColour (lit ? red : iron.brighter (0.6f)); for (float x : { b.getX() + 3, b.getRight() - 25 }) { const Box w (x, b.getY() + 3, 22, b.getHeight() - 6); g.setColour (lit ? red : iron.brighter (0.4f)); g.fillRoundedRectangle (w, 6); g.setColour (ink); g.drawRoundedRectangle (w, 6, 2.4f); }
            const Box bar (b.getX() + 25, m - 14, b.getWidth() - 50, 28); g.setColour (lit ? mustard : paper.darker (over ? 0.05f : 0.15f)); g.fillRect (bar); g.setColour (ink); g.drawRect (bar, 2.4f); g.setFont (poster (20)); g.drawText (lit ? "On" : "Off", bar, juce::Justification::centred, false);
        };
        on.setTitle ("On"); turning = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "voice", selector); open();
    }
private:
    // where each name stands round the selector: up the left side and down the right, evenly spaced so all of them stay readable
    P stop (int i) const
    {
        const int half = voices.size() / 2, side = i < half ? half : voices.size() - half; const bool left = i < half; const float tall = side > 5 ? 53.0f : 48.0f;
        const float y = tall - 2.0f * tall * (float) (left ? i : voices.size() - 1 - i) / (float) (side - 1), x = std::sqrt (60.0f * 60.0f - y * y);
        return { left ? -x : x, y };
    }
    Knob selector; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> turning;
    void drawBack (juce::Graphics& g) override
    {
        // a show bill: rays behind the strongman, and the printed sheet around him
        g.fillAll (navy); const Box bill (10, 10, 880, 580); g.setColour (paper); g.fillRect (bill);
        const Box stage (22, 100, 394, 478);
        {
            juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (stage.toNearestInt()); g.setColour (mustard); g.fillRect (stage); g.setColour (mustard.interpolatedWith (paper, 0.62f)); const P c (216, 250);
            for (int i = 0; i < 18; ++i) { const float a = juce::MathConstants<float>::twoPi * (float) i / 18.0f; juce::Path r; r.startNewSubPath (c); r.lineTo (turned (c, a - 0.087f, 700)); r.lineTo (turned (c, a + 0.087f, 700)); r.closeSubPath(); g.fillPath (r); }
        }
        g.setColour (ink); g.drawRect (stage, 3.0f); g.setColour (red); g.drawRect (bill.reduced (4), 4.0f);
        g.setColour (ink); g.setFont (poster (56)); g.drawText ("The Strongman", Box (28, 18, 410, 60), juce::Justification::centredLeft, false);
        g.setFont (labelBold (16)); g.drawText (proc.spec.tagline, Box (32, 73, 390, 20), juce::Justification::centredLeft, false);
        g.setColour (red); g.fillRect (446, 96, 424, 5); g.fillRect (446, 104, 424, 2); g.setColour (ink.withAlpha (0.5f)); g.fillRect (446, 348, 424, 2);
        g.setColour (ink); g.setFont (poster (19)); g.drawText ("Transistors", Box (452, 356, 208, 24), juce::Justification::centred, false); g.drawText ("Plugged Into", Box (665, 356, 136, 24), juce::Justification::centred, false);
        drawMaker (g, 452, 544, 26, ink);
        juce::Random rng (31); for (int i = 0; i < 2600; ++i) { g.setColour ((i % 3 ? ink : juce::Colours::white).withAlpha (0.05f + 0.05f * rng.nextFloat())); const float q = 0.8f + rng.nextFloat() * 1.4f; g.fillEllipse (10 + rng.nextFloat() * 878, 10 + rng.nextFloat() * 578, q, q); }   // old ink on old paper
    }
    void drawPicture (juce::Graphics& g) override
    {
        const bool lit = get ("bypass") < 0.5f; const float bend = lit ? juce::jlimit (0.0f, 1.0f, swell * (0.55f + 0.05f * get ("drive"))) : 0.0f;
        juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (8, 0, 390, 472); figure (g, bend, 1.6f * bend * std::sin (phase * 9.0f));
    }
};
}

juce::AudioProcessorEditor* pedal::Processor::createEditor() { return umberfield::withBookends (new StrongmanPanel (*this), apvts); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ProcessorFor<strongman::Circuit> (Spec { "The Strongman", "Bends iron bars and guitar notes",
        { "Attack", "Gate", "Level" }, { "How hard the fuzz bites. All the way up is where this circuit lives", "How firmly it shuts between notes. Low lets them ring out, high chops them off. 5 is how the pedal is normally set", "How loud it leaves the pedal" },
        "Transistors", { "AC105", "AC180", "OC71", "OC75", "OC76", "MP42", "2N1304", "2N652A", "2N1372", "2N656", "2N117", "OC81D" }, "AC105: Umberto's Telefunkens with the cooling fins, from old radio output stages. OC75: the classic set, chunky, and shuts by itself. OC76: a switching transistor, close to the AC105. MP42: the Russian ones with the wide brim, matched to a capture of Umberto's own Mark II. AC180: a bigger radio output transistor, French. OC71: the everyday one of the fifties, low gain and dark. 2N1304: American, from old computers. 2N652A: American, the most gain of all. 2N1372: Texas Instruments, close to the OC76. 2N656: Umberto's gold Texas Instruments silicon on a tired battery. It hangs on where the others shut. 2N117: the oldest silicon, very low gain and hissy. Push it with Bookends and Input. OC81D: the less common original, from some Vox and Rotosound pedals",
        { { "Strongman", 10, 5, 5.5f, 0 }, { "Let It Ring", 10, 1, 5.5f, 0 }, { "Chunky Cutoff", 10, 9, 5.5f, 0 }, { "Lighter Lift", 3, 4, 5.8f, 0 }, { "Classic OC75", 10, 5, 5.6f, 3 }, { "Slammed Shut", 10, 9, 5.7f, 3 }, { "Switching Sort", 10, 5, 5.6f, 4 }, { "Rhythm Bar", 6, 6, 5.7f, 4 }, { "Flying Saucers", 10, 5, 5.6f, 5 }, { "Umberto's Mark II", 4.6f, 5, 5.7f, 5 }, { "Telefunken Harmonics", 4.6f, 5, 5.6f, 0 }, { "Telefunken Bookends", 4.6f, 5, 5.0f, 0, true, 12.0f }, { "Iron Lung", 10, 5, 5.6f, 1 }, { "Black Glass", 10, 5, 5.6f, 2 }, { "Adding Machine", 10, 5, 5.5f, 6 }, { "Heavyweight", 10, 5, 5.5f, 7 }, { "Texas Toss", 10, 5, 5.6f, 8 }, { "Gold Medal", 10, 5, 4.8f, 9 }, { "Old Timer", 10, 2, 5.6f, 10 }, { "Radio Driver", 10, 5, 5.6f, 11 } },
        "Plugged Into", { "Guitar", "Another Pedal" }, "This circuit loads a guitar's pickup, and that is part of its sound. Pick Guitar for a guitar recorded straight in, and Another Pedal when something else comes before it",
        "2N117 Hiss", "The 2N117 is a noisy old transistor. Press to hear its hiss, or to take it away. The other sets are quiet either way" });
}
