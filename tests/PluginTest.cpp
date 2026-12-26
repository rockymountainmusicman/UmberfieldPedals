// Draws the panel to PNG and checks the plugin itself: state, presets, latency, bypass, mono.   <Name>Check <folder> [file.wav ...]
// With wav files it also prints how loud each preset comes out compared with the guitar going in.
#include "../common/Panel.h"
#include <cstdio>
#include <iostream>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
using namespace pedal;
static int fails = 0;
static void check (bool ok, const juce::String& what) { if (! ok) { std::printf ("FAIL: %s\n", what.toRawUTF8()); ++fails; } }
static std::unique_ptr<Processor> make (int in = 2, int out = 2, double rate = 48000)
{
    std::unique_ptr<Processor> p (dynamic_cast<Processor*> (createPluginFilter())); juce::AudioProcessor::BusesLayout l; l.inputBuses.add (juce::AudioChannelSet::canonicalChannelSet (in)); l.outputBuses.add (juce::AudioChannelSet::canonicalChannelSet (out));
    check (p->setBusesLayout (l), "layout"); p->setRateAndBufferSizeDetails (rate, 256); p->prepareToPlay (rate, 256); return p;
}
static float value (Processor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); }
static void set (Processor& p, const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static juce::AudioBuffer<float> play (Processor& p, juce::AudioBuffer<float> b)
{
    juce::MidiBuffer m; for (int i = 0; i < b.getNumSamples(); i += 256) { juce::AudioBuffer<float> part (b.getArrayOfWritePointers(), b.getNumChannels(), i, juce::jmin (256, b.getNumSamples() - i)); p.processBlock (part, m); } return b;
}
static juce::AudioBuffer<float> chord (int chans, float level, double secs = 1.0) { juce::AudioBuffer<float> b (chans, (int) (48000 * secs)); for (int i = 0; i < b.getNumSamples(); ++i) { double v = 0; for (double f : { 110.0, 164.8, 220.0, 277.2 }) v += 0.25 * std::sin (2 * pi * f * i / 48000.0); for (int c = 0; c < chans; ++c) b.setSample (c, i, level * (float) v); } return b; }

// loudness with the usual K weighting, ungated
static double loud (const juce::AudioBuffer<float>& b, double rate)
{
    juce::IIRFilter shelf, high; shelf.setCoefficients (juce::IIRCoefficients::makeHighShelf (rate, 1500, 0.707, juce::Decibels::decibelsToGain (4.0f))); high.setCoefficients (juce::IIRCoefficients::makeHighPass (rate, 38, 0.5));
    auto m = b; double s = 0; auto* x = m.getWritePointer (0); shelf.processSamples (x, m.getNumSamples()); high.processSamples (x, m.getNumSamples()); for (int i = 0; i < m.getNumSamples(); ++i) s += x[i] * x[i]; return 10 * std::log10 (s / m.getNumSamples() + 1e-12);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "panels"); dir.createDirectory();
    {   auto a = make(); set (*a, "drive", 7.3f); set (*a, "voice", 1); set (*a, "bypass", 1); juce::MemoryBlock s; a->getStateInformation (s); auto b = make(); b->setStateInformation (s.getData(), (int) s.getSize());
        check (std::abs (value (*b, "drive") - 7.3f) < 0.01f && value (*b, "voice") == 1 && value (*b, "bypass") == 1, "state survives"); }
    if (auto a = make(); a->spec.second != nullptr)
    {   // a second switch: saved with the song, and a song from before the pedal had one opens at its first position
        set (*a, "second", 1); juce::MemoryBlock s; a->getStateInformation (s); auto b = make(); b->setStateInformation (s.getData(), (int) s.getSize()); check (value (*b, "second") == 1, "the second switch survives");
        auto xml = juce::AudioProcessor::getXmlFromBinary (s.getData(), (int) s.getSize()); for (auto* c : xml->getChildIterator()) if (c->getStringAttribute ("id") == "second") { xml->removeChildElement (c, true); break; }
        juce::MemoryBlock old; juce::AudioProcessor::copyXmlToBinary (*xml, old); b->setStateInformation (old.getData(), (int) old.getSize()); check (value (*b, "second") == 0, "a song from before the second switch");
        auto heard = [] (float second) { auto p = make(); set (*p, "bookends", 1); set (*p, "second", second); return play (*p, chord (2, 0.4f)).getRMSLevel (0, 24000, 24000); };
        const bool same = std::abs (heard (0) - heard (1)) < 1.0e-7f; check (same == a->spec.secondIsSource, "with Bookends on, the second switch is left alone unless it says what is plugged in");
    }
    for (auto [in, out] : { std::pair<int, int> { 1, 1 }, { 1, 2 }, { 2, 2 } }) for (double rate : { 44100.0, 96000.0 })
    {   auto p = make (in, out, rate); const auto y = play (*p, chord (out, 0.4f)); check (y.getMagnitude (0, y.getNumSamples()) > 0.01f && y.getMagnitude (0, y.getNumSamples()) < 6, "sound in every layout"); check (y.getMagnitude (out - 1, 24000, 24000) > 0.01f, "sound in the last channel"); }
    {   auto p = make(); set (*p, "bypass", 1); p->prepareToPlay (48000, 256); const auto x = chord (2, 0.5f); const auto y = play (*p, x); float d = 0; for (int i = p->getLatencySamples(); i < x.getNumSamples(); ++i) d = std::max (d, std::abs (y.getSample (0, i) - x.getSample (0, i - p->getLatencySamples()))); check (d < 1e-7f, "bypass is only the reported delay"); }
    {   auto p = make(); for (int i = 0; i < p->presetNames().size(); ++i) { p->applyPreset (i); const auto y = play (*p, chord (2, 0.4f)); check (std::isfinite (y.getRMSLevel (0, 0, y.getNumSamples())), "preset " + p->presetNames()[i]); } }
    juce::AudioFormatManager formats; formats.registerBasicFormats();
    if (argc > 2)
    {
        auto p = make (1, 1, 44100); for (int i = 0; i < p->presetNames().size(); ++i)
        {
            p->applyPreset (i); double sum = 0; float top = 0; for (int f = 2; f < argc; ++f) { std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (argv[f])))); if (! r) { check (false, "read a wav"); continue; } juce::AudioBuffer<float> b (1, (int) r->lengthInSamples); r->read (&b, 0, b.getNumSamples(), 0, true, false); p->reset(); const auto y = play (*p, b); sum += loud (y, 44100) - loud (b, 44100); top = std::max (top, y.getMagnitude (0, y.getNumSamples())); }
            std::printf ("%-22s level %.2f  %+5.1f dB against the guitar, peak %.2f\n", p->presetNames()[i].toRawUTF8(), value (*p, "level"), sum / (argc - 2), top);
        }
    }
    {
        auto p = make(); std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor()); auto* panel = dynamic_cast<Panel*> (static_cast<umberfield::BookendsEditor*> (ed.get())->inside());
        auto shot = [&] (const char* name, float scale) { auto f = dir.getChildFile (juce::String (name) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds(), true, scale), o); };
        panel->pose (0.0f, 0.4f); shot ("quiet", 1.0f); if (p->spec.second != nullptr) { set (*p, "second", 1); panel->pose (0.3f, 1.0f); shot ("second", 1.0f); set (*p, "second", 0); } panel->pose (0.62f, 1.3f); shot ("playing", 1.6f); set (*p, "voice", 1); set (*p, "drive", 9.5f); set (*p, "tone", 2); panel->pose (0.95f, 2.6f); shot ("loud", 1.0f);
        set (*p, "bypass", 1); ed->setSize (ed->getWidth() * 2 / 3, ed->getHeight() * 2 / 3); panel->pose (0, 0); shot ("small", 1.0f);
    }
    std::printf (fails ? "%d checks failed\n" : "All plugin checks passed\n", fails); return fails ? 1 : 0;
}
