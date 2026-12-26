#include "../common/Panel.h"
#include "UmbersteinPlugin.h"

using namespace pedal;
using Tree = juce::AudioProcessorValueTreeState;

// ---------------------------------------------------------------- the plugin
namespace
{
struct Preset { const char* name; float focus, clarity, graft, life; int from, shape, air; };
const std::vector<Preset> presets
{
    { "It Stirs",         2.5f, 5.0f, 5.0f,  3.0f, 1, 1, 1 },      // the first one is how it opens
    { "Half and Half",    4.5f, 5.5f, 5.0f,  5.0f, 1, 1, 0 },
    { "Dull Guitar Revived", 3.5f, 7.0f, 8.0f, 4.0f, 1, 1, 0 },
    { "Pick Attack",      1.5f, 6.5f, 10.0f, 0.0f, 0, 0, 0 },
    { "Glued-On Air",     0.0f, 6.5f, 6.0f,  6.0f, 1, 1, 2 },
    { "Old Tape Transfusion", 2.0f, 6.5f, 10.0f, 7.0f, 1, 0, 1 },
    { "Voice in the Tower", 3.0f, 5.5f, 3.5f, 2.0f, 1, 0, 2 },
    { "Whole Mix, Lightly", 1.5f, 4.0f, 3.0f, 2.0f, 1, 1, 2 },
    { "Shelves Only",     3.5f, 5.0f, 0.0f,  3.0f, 1, 1, 1 },
    { "Harmonics Only",   0.0f, 6.0f, 10.0f, 8.0f, 0, 1, 0 },
    { "Undying Battery",  0.0f, 7.0f, 10.0f, 4.0f, 1, 1, 0 },      // Umberto: "it reminds me of the dying battery without it dying"
    { "Angry Villagers",  6.5f, 8.0f, 8.0f, 10.0f, 0, 0, 0 },
};
}

Tree::ParameterLayout UmbersteinProcessor::layout()
{
    using namespace juce; Tree::ParameterLayout l; const auto& p = presets.front();
    auto knob = [&l] (const char* id, const char* name, NormalisableRange<float> r, float def, const char* unit)
    {
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def, AudioParameterFloatAttributes()
            .withStringFromValueFunction ([unit] (float v, int) { return (*unit != 0 && v > 0.04f ? "+" : "") + String (std::abs (v) < 0.05f ? 0.0f : v, 1) + unit; })
            .withValueFromStringFunction ([] (const String& t) { return t.trim().getFloatValue(); })));
    };
    auto choice = [&l] (const char* id, const char* name, StringArray of, int def) { l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, of, def)); };
    knob ("focus", "Focus", { 0, 10 }, p.focus, ""); knob ("clarity", "Clarity", { 0, 10 }, p.clarity, ""); knob ("graft", "Graft", { 0, 10 }, p.graft, ""); knob ("life", "Life", { 0, 10 }, p.life, ""); knob ("output", "Output", { -18, 12 }, 0, " dB");
    choice ("from", "Focus Range", { "Lift", "Open" }, p.from); choice ("shape", "Focus Shape", { "Tight", "Diffuse" }, p.shape); choice ("air", "Clarity Range", { "Presence", "Sheen", "Shimmer", "Silk" }, p.air);
    choice ("listen", "Only What's Added", { "Off", "On" }, 0); l.add (std::make_unique<AudioParameterBool> (ParameterID { "bypass", 1 }, "Bypass", false));
    return l;
}

UmbersteinProcessor::UmbersteinProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "UMBERSTEIN", umberfield::Bookends::with (layout()))
{
    static const char* ids[] = { "focus", "clarity", "graft", "life", "output", "from", "shape", "air", "listen", "bypass" };
    for (size_t i = 0; i < value.size(); ++i) value[i] = apvts.getRawParameterValue (ids[i]);
}

bool UmbersteinProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto in = b.getMainInputChannelSet(), out = b.getMainOutputChannelSet(); const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    return (in == mono && (out == mono || out == stereo)) || (in == stereo && out == stereo);
}

umberstein::Settings UmbersteinProcessor::settings() const
{
    umberstein::Settings s; auto v = [this] (int i) { return value[(size_t) i]->load(); };
    s.focus = v (0) * 0.1; s.clarity = v (1) * 0.1; s.graft = v (2) * 0.1; s.life = v (3) * 0.1; s.from = juce::roundToInt (v (5)); s.shape = juce::roundToInt (v (6)); s.air = juce::roundToInt (v (7)); return s;
}
void UmbersteinProcessor::outside() { engine.outside (value[8]->load() > 0.5f, juce::Decibels::decibelsToGain ((double) value[4]->load()), value[9]->load() > 0.5f); }

void UmbersteinProcessor::prepareToPlay (double rate, int) { bookends.prepare (rate); outside(); engine.prepare (rate, settings()); setLatencySamples (engine.latency()); }

void UmbersteinProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    const auto bookended = bookends.around (buffer); juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(), channels = juce::jmin (2, getMainBusNumInputChannels(), buffer.getNumChannels()); if (n == 0 || channels == 0) return;
    outside(); engine.added = 0.0f; engine.process (buffer.getArrayOfWritePointers(), channels, n, settings());
    if (channels == 1 && getMainBusNumOutputChannels() > 1 && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    if (value[9]->load() < 0.5f && engine.added > loudest.load()) loudest.store (engine.added);
}

juce::StringArray UmbersteinProcessor::presetNames() { juce::StringArray n; for (auto& p : presets) n.add (p.name); return n; }
void UmbersteinProcessor::applyPreset (int i)
{
    if (! juce::isPositiveAndBelow (i, (int) presets.size())) return;
    auto set = [this] (const char* id, float v) { auto* q = apvts.getParameter (id); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); };
    const auto& p = presets[(size_t) i]; set ("focus", p.focus); set ("clarity", p.clarity); set ("graft", p.graft); set ("life", p.life); set ("from", (float) p.from); set ("shape", (float) p.shape); set ("air", (float) p.air);
}
void UmbersteinProcessor::getStateInformation (juce::MemoryBlock& d) { if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, d); }
void UmbersteinProcessor::setStateInformation (const void* data, int size) { if (auto xml = getXmlFromBinary (data, size)) if (xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml)); }

// ---------------------------------------------------------------- the panel: a laboratory picture from a 1930s movie house
namespace
{
const juce::Colour paper { 0xfff0e2bd }, ink { 0xff17151c }, night { 0xff1f2c47 }, dusk { 0xff3d5474 }, orange { 0xffd9622b }, moon { 0xfff3d98a }, warm { 0xffe3b78c }, cold { 0xff8fa9b0 }, brass { 0xffc79a45 }, cloth { 0xff4a3a35 }, spark { 0xfffff6cf };
juce::Font poster (float h) { static auto t = face (PedalFonts::LimelightRegular_ttf, PedalFonts::LimelightRegular_ttfSize); return juce::Font (juce::FontOptions (t).withHeight (h)); }
const juce::PathStrokeType line (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
void shape (juce::Graphics& g, const juce::Path& p, juce::Colour c, float shade = 0.0f) { g.setColour (c); g.fillPath (p); if (shade > 0.0f) { g.setColour (ink.withAlpha (0.55f)); hatch (g, p, 5.5f, shade, 1.0f, 0.42f); } g.setColour (ink); g.strokePath (p, line); }
juce::Path mirrored (juce::Path p, float cx) { p.applyTransform (juce::AffineTransform (-1, 0, 2 * cx, 0, 1, 0)); return p; }

// one crooked spark between two points; it takes a new path at every step of the clock
void lightning (juce::Graphics& g, P a, P b, float wild, int seed, float w)
{
    juce::Random r (seed); juce::Path p; p.startNewSubPath (a); const auto d = b - a; const float l = juce::jmax (1.0f, d.getDistanceFromOrigin()); const P n (-d.y / l, d.x / l);
    for (int i = 1; i < 9; ++i) { const float t = (float) i / 9.0f, arch = std::sin (t * juce::MathConstants<float>::pi) * l * 0.16f; p.lineTo (a + d * t + n * ((r.nextFloat() - 0.5f) * wild - (n.y > 0 ? arch : -arch))); } p.lineTo (b);
    g.setColour (orange.withAlpha (0.4f)); g.strokePath (p, juce::PathStrokeType (w * 3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour (spark); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// The creature, in a 400 x 480 box: two men sewn together down the middle, with gramophone horns for ears. alive: 0 asleep, 1 wide awake
void creature (juce::Graphics& g, float alive, int beat)
{
    const float cx = 200, eye = 218;
    // shoulders: a tailcoat on one side, a boiler suit on the other
    juce::Path coat; coat.startNewSubPath (cx, 376); coat.lineTo (152, 372); coat.quadraticTo (52, 392, 26, 482); coat.lineTo (cx, 482); coat.closeSubPath(); shape (g, coat, cloth, 0.0f); shape (g, mirrored (coat, cx), dusk.darker (0.25f), 0.5f);
    juce::Path neck; neck.startNewSubPath (cx, 330); neck.lineTo (158, 330); neck.lineTo (150, 392); neck.quadraticTo (176, 410, cx, 412); neck.closeSubPath(); shape (g, neck, warm.darker (0.12f)); shape (g, mirrored (neck, cx), cold.darker (0.15f), 0.45f);
    juce::Path lapel; lapel.startNewSubPath (150, 380); lapel.lineTo (cx, 482); lapel.lineTo (116, 482); lapel.lineTo (104, 420); lapel.closeSubPath(); shape (g, lapel, paper.darker (0.08f)); shape (g, mirrored (lapel, cx), orange.darker (0.25f), 0.4f);
    // horns
    juce::Path horn; horn.startNewSubPath (98, 226); horn.quadraticTo (70, 224, 40, 176); horn.lineTo (20, 270); horn.quadraticTo (66, 246, 98, 246); horn.closeSubPath();
    for (bool right : { false, true })
    {
        shape (g, right ? mirrored (horn, cx) : horn, brass, right ? 0.5f : 0.0f); juce::Path bell; bell.addEllipse (-17, -50, 34, 100); bell.applyTransform (juce::AffineTransform::rotation (0.2f).translated (30, 223)); shape (g, right ? mirrored (bell, cx) : bell, brass.brighter (0.35f));
        juce::Path deep; deep.addEllipse (-9, -34, 18, 68); deep.applyTransform (juce::AffineTransform::rotation (0.2f).translated (29, 223)); g.setColour (ink); g.fillPath (right ? mirrored (deep, cx) : deep);
        if (alive > 0.08f) { g.setColour (moon.withAlpha (juce::jmin (1.0f, alive * 1.5f))); for (int i = 0; i < 3; ++i) { juce::Path wave; const float r = 34 + 15.0f * (float) i + 5.0f * (float) (beat % 3); wave.addCentredArc (30, 223, r * 0.55f, r, 0.2f, 3.9f, 5.5f, true); g.strokePath (right ? mirrored (wave, cx) : wave, juce::PathStrokeType (3.0f - 0.6f * (float) i)); } }
    }
    // the head, half and half
    juce::Path half; half.startNewSubPath (cx, 92); half.cubicTo (122, 92, 88, 150, 92, 222); half.cubicTo (94, 262, 106, 292, 122, 322); half.quadraticTo (150, 362, cx, 366); half.closeSubPath();
    shape (g, half, warm); shape (g, mirrored (half, cx), cold, 0.62f);
    // left: combed hair and a monocle. right: bald, with a riveted patch
    juce::Path hair; hair.startNewSubPath (cx, 88); hair.cubicTo (122, 84, 82, 132, 92, 206); hair.quadraticTo (106, 190, 108, 164); hair.quadraticTo (150, 158, cx, 124); hair.closeSubPath(); shape (g, hair, ink.brighter (0.12f)); g.setColour (paper.withAlpha (0.5f)); for (int i = 0; i < 4; ++i) cutLine (g, { 186.0f, 101.0f + 6.0f * (float) i }, { 116.0f - 3.0f * (float) i, 142.0f + 7.0f * (float) i }, 1.4f);
    juce::Path patch; patch.addQuadrilateral (232, 122, 280, 144, 272, 176, 226, 160); shape (g, patch, brass.darker (0.15f)); g.setColour (ink); for (auto q : { P (238, 131), P (272, 149), P (266, 167), P (233, 153) }) g.fillEllipse (q.x - 2.6f, q.y - 2.6f, 5.2f, 5.2f);
    // electrodes on top, where the arc jumps
    for (bool right : { false, true })
    {
        const float s = right ? 1.0f : -1.0f, x = cx + 46 * s; juce::Path stand; stand.addQuadrilateral (x - 13, 106, x + 13, 106, x + 8 + 12 * s, 58, x - 8 + 12 * s, 58); shape (g, stand, right ? brass.darker (0.3f) : brass);
        g.setColour (ink); for (int i = 1; i < 5; ++i) { const float y = 106 - 10.0f * (float) i, m = x + 2.5f * s * (float) i; g.drawLine (m - 12 + (float) i, y, m + 12 - (float) i, y - 2 * s, 2.4f); }
        juce::Path ball; ball.addEllipse (x + 12 * s - 13, 34, 26, 26); shape (g, ball, right ? cold.brighter (0.3f) : moon);
    }
    if (alive > 0.05f) { lightning (g, { cx - 46, 44 }, { cx + 46, 44 }, 8 + 26 * alive, beat * 7 + 1, 2.2f + 2.4f * alive); if (alive > 0.45f) lightning (g, { cx - 48, 40 }, { cx + 48, 40 }, 50 * alive, beat * 13 + 5, 1.8f); }
    // brows and eyes
    g.setColour (ink); cutLine (g, { 116, 194 - 12 * alive }, { 182, 198 - 5 * alive }, 7.0f); cutLine (g, { 220, 198 - 2 * alive }, { 288, 190 - 14 * alive }, 9.0f);
    {   juce::Path lens; lens.addEllipse (150 - 28, eye - 24, 56, 50); g.setColour (paper); g.fillPath (lens); const float open = 4 + 17 * alive; juce::Path white; white.addEllipse (150 - 19, eye - open * 0.5f, 38, open); g.setColour (juce::Colours::white); g.fillPath (white); g.setColour (ink); g.strokePath (white, juce::PathStrokeType (2.4f)); g.saveState(); g.reduceClipRegion (white); g.fillEllipse (150 - 8, eye - 8, 16, 16); g.restoreState();
        g.setColour (warm); juce::Path lid; lid.addEllipse (150 - 22, eye - 20, 44, 40); g.setColour (brass); g.strokePath (lens, juce::PathStrokeType (7)); g.setColour (ink); g.strokePath (lens, juce::PathStrokeType (1.6f)); g.drawEllipse (150 - 32, eye - 28, 64, 58, 2.2f); juce::Path chain; chain.startNewSubPath (122, eye + 14); chain.quadraticTo (92, 300, 132, 402); juce::Path dots; const float d[] = { 1.0f, 6.0f }; juce::PathStrokeType (3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createDashedStroke (dots, chain, d, 2); g.fillPath (dots); }
    {   // the other eye is a radio tube, and it lights
        const P c (252, eye); g.setColour (ink); g.fillEllipse (c.x - 29, c.y - 27, 58, 56); if (alive > 0.02f) { g.setGradientFill (juce::ColourGradient (orange.withAlpha (0.95f * juce::jmin (1.0f, 0.35f + alive)), c.x, c.y, orange.withAlpha (0.0f), c.x + 52, c.y, true)); g.fillEllipse (c.x - 52, c.y - 52, 104, 104); }
        g.setColour (juce::Colour (0xff5b3d2c).interpolatedWith (spark, juce::jmin (1.0f, alive * 1.3f))); g.fillEllipse (c.x - 19, c.y - 17, 38, 36); g.setColour (ink); g.drawEllipse (c.x - 19, c.y - 17, 38, 36, 2.6f); juce::Path coil; coil.startNewSubPath (c.x - 11, c.y + 9); for (int i = 0; i < 5; ++i) coil.lineTo (c.x - 7 + 4.5f * (float) i, c.y + (i % 2 ? 7.0f : -7.0f)); coil.lineTo (c.x + 13, c.y + 9); g.setColour (ink.interpolatedWith (orange, juce::jmin (1.0f, alive * 1.6f))); g.strokePath (coil, juce::PathStrokeType (2.8f)); }
    // nose, and a radio's grille for a mouth
    { juce::Path nose; nose.startNewSubPath (188, 226); nose.quadraticTo (176, 268, 182, 276); nose.quadraticTo (200, 286, 219, 276); nose.quadraticTo (222, 262, 212, 226); g.setColour (ink); g.strokePath (nose, line); }
    { const float h = 20 + 16 * alive; const Box m (146, 306 - h * 0.25f, 108, h); g.setColour (ink); g.fillRoundedRectangle (m, 9); g.setColour (moon.interpolatedWith (orange, alive)); for (int i = 0; i < 9; ++i) g.fillRoundedRectangle (m.getX() + 8 + 10.6f * (float) i, m.getY() + 5, 6.4f, m.getHeight() - 10, 2); }
    // the seam and its stitches
    { juce::Path seam; seam.startNewSubPath (cx, 92); const float zig[] = { -4, 5, -5, 3, -3 }; for (int i = 0; i < 5; ++i) seam.lineTo (cx + zig[i], 122 + 24.0f * (float) i); g.setColour (ink); g.strokePath (seam, juce::PathStrokeType (3.6f)); for (int i = 0; i < 5; ++i) g.drawLine (cx - 11, 108 + 24.0f * (float) i, cx + 11, 113 + 24.0f * (float) i, 3.4f); g.drawLine (cx, 336, cx, 366, 3.4f); g.drawLine (cx - 10, 344, cx + 10, 348, 3.2f); g.drawLine (cx, 368, cx, 410, 3.4f); for (float y : { 378.0f, 394.0f }) g.drawLine (cx - 11, y, cx + 11, y + 4, 3.2f); }
}

class UmbersteinPanel final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int W = 900, H = 600;
    explicit UmbersteinPanel (UmbersteinProcessor& p) : AudioProcessorEditor (p), proc (p), bar (p, "Umberstein", UmbersteinProcessor::presetNames(), [&p] (int i) { p.applyPreset (i); })
    {
        setLookAndFeel (&look); addAndMakeVisible (content); emblem = juce::Drawable::parseSVGPath (emblemPath);
        back.draw = [this] (juce::Graphics& g) { drawBack (g); }; picture.draw = [this] (juce::Graphics& g) { g.reduceClipRegion (3, 3, 388, 474); creature (g, get ("bypass") < 0.5f ? swell : 0.0f, beat); };
        back.setBounds (0, 0, W, H); picture.setBounds (22, 100, 394, 480); for (auto* c : { &back, &picture }) { c->setInterceptsMouseClicks (false, false); content.addAndMakeVisible (c); }
        bar.setBounds (446, 34, 424, 32); content.addAndMakeVisible (bar);
        struct K { const char* id; const char* name; const char* low; const char* high; float x, y, r; const char* help; };
        static const K ks[] = {
            { "focus", "Focus", "", "", 552, 172, 44, "Raises the upper middle and everything above it, beside the untouched sound. 0 leaves it out" },
            { "clarity", "Clarity", "", "", 764, 172, 44, "Raises the treble above that. What goes into it is up to Graft. 0 leaves it out" },
            { "graft", "Graft", "own", "grown", 512, 422, 35, "What Clarity adds. At 0 it is the recording's own treble. At 10 it is new treble, grown from the Focus range below it. In between you get both" },
            { "life", "Life", "twitch", "alive", 658, 422, 35, "How long the grown treble lives. At 0 it twitches at the start of each note. At 10 it stays alive for the whole note" },
            { "output", "Output", "", "", 804, 422, 35, "How loud it all leaves" } };
        for (int i = 0; i < 5; ++i)
        {
            auto& k = knobs[i]; const auto& s = ks[i]; k.setName (s.name); k.setTitle (s.name); k.setTooltip (s.help); k.place (s.x, s.y, s.r);
            attached.push_back (std::make_unique<Tree::SliderAttachment> (proc.apvts, s.id, k)); auto* q = proc.apvts.getParameter (s.id); k.setDoubleClickReturnValue (true, q->convertFrom0to1 (q->getDefaultValue()));
            k.draw = [low = juce::String (s.low), high = juce::String (s.high)] (juce::Graphics& g, const Knob& kn, P c, float r, float angle) { drawKnob (g, kn, c, r, angle, low, high); }; content.addAndMakeVisible (k);
        }
        auto row = [this] (const char* id, juce::StringArray names, std::vector<Box> places, juce::StringArray help)
        {
            for (int i = 0; i < names.size(); ++i) { auto* b = plates.add (new Press (names[i], help[i])); b->onClick = [this, id, i] { put (id, (float) i); }; b->draw = drawPlate; b->setBounds (places[(size_t) i].toNearestInt()); content.addAndMakeVisible (b); links.push_back ({ id, i }); }
        };
        row ("from", { "Lift", "Open" }, { { 454, 278, 96, 32 }, { 554, 278, 96, 32 } }, { "Focus starts near 800 Hz: body and bite. Grown treble comes from here up", "Focus starts near 3 kHz: leaves the middle alone. Grown treble comes from here up" });
        row ("shape", { "Tight", "Diffuse" }, { { 454, 314, 96, 32 }, { 554, 314, 96, 32 } }, { "Focus eases off again above 14 kHz", "Focus stays up all the way to the top" });
        row ("air", { "Presence", "Sheen", "Shimmer", "Silk" }, { { 666, 278, 96, 32 }, { 766, 278, 96, 32 }, { 666, 314, 96, 32 }, { 766, 314, 96, 32 } }, { "Clarity from about 5 kHz", "Clarity from about 9 kHz", "Clarity from about 19 kHz: a gentle slope up to it", "Clarity from about 39 kHz: only the foot of the slope can be heard" });
        listen.setBounds (640, 538, 126, 34); listen.setTitle ("Only what is added"); listen.draw = [] (juce::Graphics& g, Box b, const juce::String& t, bool lit, bool over)
        {
            const Box lamp (b.getX() + 4, b.getCentreY() - 8, 16, 16); g.setColour (lit ? orange : paper.darker (over ? 0.05f : 0.18f)); g.fillEllipse (lamp); g.setColour (ink); g.drawEllipse (lamp, 2.2f); g.setFont (labelBold (16)); g.drawText (t, b.withTrimmedLeft (27), juce::Justification::centredLeft, false);
        };
        listen.onClick = [this] { put ("listen", get ("listen") > 0.5f ? 0.0f : 1.0f); }; content.addAndMakeVisible (listen);
        on.setBounds (778, 526, 92, 54); on.onClick = [this] { put ("bypass", get ("bypass") > 0.5f ? 0.0f : 1.0f); }; content.addAndMakeVisible (on);
        on.draw = [] (juce::Graphics& g, Box b, const juce::String&, bool lit, bool over)          // the big knife switch on the laboratory wall
        {
            const Box base = b.reduced (3); g.setColour (lit ? orange : dusk.brighter (over ? 0.2f : 0.05f)); g.fillRoundedRectangle (base, 5); g.setColour (ink); g.drawRoundedRectangle (base, 5, 2.4f); const P pivot (base.getX() + 17, base.getCentreY() + 8), tip = lit ? P (base.getRight() - 14, pivot.y) : P (base.getX() + 38, base.getY() + 7);
            for (float x : { pivot.x, base.getRight() - 14 }) { g.setColour (brass); g.fillRect (x - 5, pivot.y - 7, 10.0f, 14.0f); g.setColour (ink); g.drawRect (x - 5, pivot.y - 7, 10.0f, 14.0f, 1.8f); }
            g.setColour (ink); g.drawLine ({ pivot, tip }, 8); g.setColour (moon); g.drawLine ({ pivot, tip }, 4); g.setColour (ink); g.fillEllipse (tip.x - 6, tip.y - 6, 12, 12); g.setFont (poster (18)); g.setColour (lit ? ink : paper); g.drawText (lit ? "On" : "Off", lit ? base.withHeight (24).translated (0, 1) : base.withTrimmedLeft (38).withHeight (24).translated (0, 2), juce::Justification::centred, false);
        };
        sync(); startTimerHz (30); const int w = juce::jlimit (W * 2 / 3, W * 2, (int) proc.apvts.state.getProperty ("width", W));
        setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) W / H); setResizeLimits (W * 2 / 3, H * 2 / 3, W * 2, H * 2); setSize (w, juce::roundToInt ((float) w * (float) H / (float) W));
    }
    ~UmbersteinPanel() override { stopTimer(); setLookAndFeel (nullptr); }
    void resized() override { content.setBounds (0, 0, W, H); content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); proc.apvts.state.setProperty ("width", getWidth(), nullptr); }
    void pose (float level, int atBeat) { stopTimer(); swell = level; beat = atBeat; sync(); repaint(); }

private:
    float get (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void put (const char* id, float v) { auto* q = proc.apvts.getParameter (id); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); sync(); }
    void sync()
    {
        for (int i = 0; i < plates.size(); ++i) plates[i]->setToggleState (juce::roundToInt (get (links[(size_t) i].first)) == links[(size_t) i].second, juce::dontSendNotification);
        listen.setToggleState (get ("listen") > 0.5f, juce::dontSendNotification); on.setToggleState (get ("bypass") < 0.5f, juce::dontSendNotification);
    }
    void timerCallback() override
    {
        sync(); const float goal = juce::jlimit (0.0f, 1.0f, 1.0f + (juce::Decibels::gainToDecibels (proc.loudest.exchange (0.0f), -80.0f) + 10.0f) / 40.0f), before = swell;
        swell += (goal - swell) * (goal > swell ? 0.6f : 0.1f); if (swell < 0.004f) swell = 0.0f; if (++tick % 3 == 0) ++beat;
        if (swell > 0.0f || before > 0.0f) picture.repaint();
    }
    static void drawKnob (juce::Graphics& g, const Knob& k, P c, float r, float angle, const juce::String& low, const juce::String& high)
    {
        // a laboratory dial: a brass skirt with its marks, and a fluted black bakelite knob
        for (int n = 0; n <= 10; ++n) { const float a = ((float) n / 5.0f - 1.0f) * Knob::sweep; g.setColour (a <= angle + 0.01f ? orange : ink.withAlpha (0.45f)); g.drawLine ({ turned (c, a, r + 5), turned (c, a, r + (n % 5 == 0 ? 14.0f : 10.0f)) }, n % 5 == 0 ? 3.0f : 2.0f); }
        g.setColour (ink.withAlpha (0.3f)); g.fillEllipse (c.x - r + 3, c.y - r + 6, r * 2, r * 2); g.setGradientFill (juce::ColourGradient (brass.brighter (0.6f), c.x - r * 0.7f, c.y - r * 0.7f, brass.darker (0.45f), c.x + r * 0.7f, c.y + r * 0.7f, false)); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2); g.setColour (ink); g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 2.2f);
        juce::Path flute; for (int i = 0; i <= 96; ++i) { const float a = juce::MathConstants<float>::twoPi * (float) i / 96.0f; const auto q = turned (c, a + angle, r * (0.735f + 0.035f * std::cos (a * 12))); i == 0 ? flute.startNewSubPath (q) : flute.lineTo (q); } flute.closeSubPath();
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4b4650), c.x - r * 0.5f, c.y - r * 0.6f, ink, c.x + r * 0.4f, c.y + r * 0.5f, false)); g.fillPath (flute); g.setColour (ink); g.strokePath (flute, juce::PathStrokeType (1.6f)); g.setColour (juce::Colours::white.withAlpha (0.13f)); g.drawEllipse (c.x - r * 0.48f, c.y - r * 0.48f, r * 0.96f, r * 0.96f, 2);
        g.setColour (paper); g.drawLine ({ turned (c, angle, r * 0.26f), turned (c, angle, r * 0.7f) }, 4.4f); g.setColour (ink); g.drawLine ({ turned (c, angle, r * 0.8f), turned (c, angle, r * 0.98f) }, 3);
        auto w = k.words(); g.setColour (ink); g.setFont (poster (r > 40 ? 25.0f : 22.0f)); g.drawText (k.getName(), w.removeFromTop (r > 40 ? 27.0f : 24.0f), juce::Justification::centred, false);
        g.setFont (labelBold (16)); g.setColour (ink.withAlpha (k.over || k.hasKeyboardFocus (false) ? 1.0f : 0.8f)); g.drawText (const_cast<Knob&> (k).getTextFromValue (k.getValue()), w.removeFromTop (18), juce::Justification::centred, false);
        if (low.isNotEmpty()) { g.setFont (label (15)); g.setColour (ink.withAlpha (0.8f)); const float y = c.y + r + 35; g.drawText (low, Box (0, y, c.x - 19, 18), juce::Justification::centredRight, false); g.drawText (high, Box (c.x + 19, y, (float) k.getWidth() - c.x - 19, 18), juce::Justification::centredLeft, false); }
    }
    static void drawPlate (juce::Graphics& g, Box b, const juce::String& t, bool lit, bool over)       // enamel plates, screwed on
    {
        b = b.reduced (2); g.setColour (lit ? night : paper.brighter (over ? 0.6f : 0.25f)); g.fillRoundedRectangle (b, 4); g.setColour (ink); g.drawRoundedRectangle (b, 4, 2); g.setColour (lit ? moon : ink.withAlpha (0.45f)); for (float x : { b.getX() + 5, b.getRight() - 9 }) g.fillEllipse (x, b.getCentreY() - 2, 4, 4);
        g.setColour (lit ? moon : ink); g.setFont (labelBold (16)); g.drawText (t, b, juce::Justification::centred, false);
    }
    void drawBack (juce::Graphics& g)
    {
        g.fillAll (ink); const Box bill (10, 10, 880, 580), stage (22, 100, 394, 478); g.setColour (paper); g.fillRect (bill);
        {   // the laboratory at night: an arched window, the moon, and a storm
            juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (stage.toNearestInt()); g.setGradientFill (juce::ColourGradient (dusk, 219, 330, night.darker (0.35f), 219, 80, false)); g.fillRect (stage); g.setColour (moon.withAlpha (0.16f)); g.fillEllipse (42, 108, 150, 150); g.setColour (moon); g.fillEllipse (66, 132, 102, 102); g.setColour (moon.darker (0.16f)); for (auto q : { Box (92, 154, 22, 18), Box (128, 176, 15, 13), Box (96, 196, 12, 10) }) g.fillEllipse (q);
            g.setColour (night.darker (0.5f)); for (int i = 0; i < 3; ++i) { const float y = 176.0f + 26.0f * (float) i, x = 34.0f + 40.0f * (float) i; juce::Path c; c.addRoundedRectangle (x, y, 120.0f, 9.0f, 4.5f); g.fillPath (c); }
            juce::Path bolt; bolt.startNewSubPath (372, 100); bolt.lineTo (340, 168); bolt.lineTo (362, 166); bolt.lineTo (334, 236); bolt.lineTo (390, 150); bolt.lineTo (368, 152); bolt.lineTo (398, 100); bolt.closeSubPath(); g.setColour (moon); g.fillPath (bolt); g.setColour (ink); g.strokePath (bolt, juce::PathStrokeType (2));
            juce::Path hills; hills.startNewSubPath (22, 440); hills.quadraticTo (90, 380, 160, 430); hills.quadraticTo (300, 350, 416, 420); hills.lineTo (416, 580); hills.lineTo (22, 580); hills.closeSubPath(); g.setColour (ink); g.fillPath (hills);
        }
        g.setColour (ink); g.drawRect (stage, 3.0f); g.setColour (orange); g.drawRect (bill.reduced (4), 4.0f); g.setColour (ink); g.setFont (poster (62)); g.drawText ("Umberstein", Box (28, 16, 410, 62), juce::Justification::centredLeft, false);
        g.setFont (labelBold (16)); g.drawText ("An overdrive for your high end", Box (32, 75, 390, 20), juce::Justification::centredLeft, false);
        g.setColour (orange); g.fillRect (446, 88, 424, 5); g.fillRect (446, 96, 424, 2); g.setColour (ink.withAlpha (0.5f)); g.fillRect (446, 362, 424, 2); g.fillRect (657, 120, 2, 226);
        g.setColour (ink); g.fillPath (emblem, juce::AffineTransform::scale (26 / 1024.0f).translated (452, 542)); g.setFont (labelBold (16)); g.drawText ("Umberfield Audio", Box (485, 542, 150, 26), juce::Justification::centredLeft, false);
        juce::Random rng (31); for (int i = 0; i < 2600; ++i) { g.setColour ((i % 3 ? ink : juce::Colours::white).withAlpha (0.05f + 0.05f * rng.nextFloat())); const float q = 0.8f + rng.nextFloat() * 1.4f; g.fillEllipse (10 + rng.nextFloat() * 878, 10 + rng.nextFloat() * 578, q, q); }
    }
    struct Layer final : juce::Component { std::function<void (juce::Graphics&)> draw; void paint (juce::Graphics& g) override { draw (g); } };
    UmbersteinProcessor& proc; Look look { { paper, ink, orange } }; juce::Component content; Layer back, picture; ufx::PresetBar bar; Knob knobs[5]; juce::OwnedArray<Press> plates; std::vector<std::pair<const char*, int>> links;
    Press listen { "Only Added", "Hear only what is added, without the untouched sound" }, on { "On", "On, or off to hear the sound as it came in" };
    std::vector<std::unique_ptr<Tree::SliderAttachment>> attached; juce::Path emblem; float swell = 0; int beat = 0, tick = 0; juce::TooltipWindow tips { this, 600 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UmbersteinPanel)
};
}

void umbersteinPose (juce::AudioProcessorEditor& e, float level, int beat) { dynamic_cast<UmbersteinPanel&> (*static_cast<umberfield::BookendsEditor&> (e).inside()).pose (level, beat); }
juce::AudioProcessorEditor* UmbersteinProcessor::createEditor() { return umberfield::withBookends (new UmbersteinPanel (*this), apvts); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new UmbersteinProcessor(); }
