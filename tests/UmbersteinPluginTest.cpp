// Draws Umberstein's panel to PNG and checks the plugin: state, presets, latency, bypass, layouts.   UmbersteinCheck <folder> [in.wav out-prefix]
// With a wav it also writes what each preset makes of it, and prints how much louder it gets.
#include "../umberstein/UmbersteinPlugin.h"
#include <cstdio>
static int fails = 0;
static void check (bool ok, const juce::String& what) { if (! ok) { std::printf ("FAIL: %s\n", what.toRawUTF8()); ++fails; } }
static std::unique_ptr<UmbersteinProcessor> make (int in = 2, int out = 2, double rate = 48000)
{
    auto p = std::make_unique<UmbersteinProcessor>(); juce::AudioProcessor::BusesLayout l; l.inputBuses.add (juce::AudioChannelSet::canonicalChannelSet (in)); l.outputBuses.add (juce::AudioChannelSet::canonicalChannelSet (out));
    check (p->setBusesLayout (l), "layout"); p->setRateAndBufferSizeDetails (rate, 256); p->prepareToPlay (rate, 256); return p;
}
static void set (UmbersteinProcessor& p, const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static juce::AudioBuffer<float> play (UmbersteinProcessor& p, juce::AudioBuffer<float> b) { juce::MidiBuffer m; for (int i = 0; i < b.getNumSamples(); i += 256) { juce::AudioBuffer<float> part (b.getArrayOfWritePointers(), b.getNumChannels(), i, juce::jmin (256, b.getNumSamples() - i)); p.processBlock (part, m); } return b; }
static juce::AudioBuffer<float> chord (int chans) { juce::AudioBuffer<float> b (chans, 48000); for (int i = 0; i < 48000; ++i) { double v = 0; for (double f : { 220.0, 1108.7, 2217.5, 3520.0 }) v += 0.1 * std::sin (2 * pedal::pi * f * i / 48000.0); for (int c = 0; c < chans; ++c) b.setSample (c, i, (float) v); } return b; }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "panels"); dir.createDirectory(); const auto names = UmbersteinProcessor::presetNames();
    {   auto a = make(); set (*a, "graft", 7.3f); set (*a, "air", 3); set (*a, "listen", 1); set (*a, "bypass", 1); juce::MemoryBlock s; a->getStateInformation (s); auto b = make(); b->setStateInformation (s.getData(), (int) s.getSize());
        for (auto [id, v] : { std::pair<const char*, float> { "graft", 7.3f }, { "air", 3.0f }, { "listen", 1.0f }, { "bypass", 1.0f } }) check (std::abs (b->apvts.getRawParameterValue (id)->load() - v) < 0.01f, juce::String ("state survives: ") + id); }
    for (auto [in, out] : { std::pair<int, int> { 1, 1 }, { 1, 2 }, { 2, 2 } }) for (double rate : { 44100.0, 96000.0, 192000.0 }) { auto p = make (in, out, rate); const auto y = play (*p, chord (out)); const float m = y.getMagnitude (out - 1, 24000, 24000); check (m > 0.05f && m < 3, "sound in every layout"); }
    {   auto p = make(); set (*p, "bypass", 1); p->prepareToPlay (48000, 256); const auto x = chord (2); const auto y = play (*p, x); float d = 0; const int l = p->getLatencySamples(); for (int i = l; i < x.getNumSamples(); ++i) d = std::max (d, std::abs (y.getSample (0, i) - x.getSample (0, i - l))); check (d <= 0, "bypass is only the reported delay"); }
    {   auto p = make(); for (int i = 0; i < names.size(); ++i) { p->applyPreset (i); const auto y = play (*p, chord (2)); check (std::isfinite (y.getRMSLevel (0, 0, y.getNumSamples())) && y.getMagnitude (0, y.getNumSamples()) < 4, "preset " + names[i]); } }
    if (argc > 3)
    {
        juce::AudioFormatManager formats; formats.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (argv[2])))); check (r != nullptr, "read a wav");
        if (r) for (int i = 0; i < names.size(); ++i)
        {
            juce::AudioBuffer<float> b (2, (int) r->lengthInSamples); r->read (&b, 0, b.getNumSamples(), 0, true, true); auto p = make (2, 2, r->sampleRate); p->applyPreset (i); p->prepareToPlay (r->sampleRate, 256); const auto y = play (*p, b);
            std::printf ("%-24s %+5.1f dB, peak %.2f\n", names[i].toRawUTF8(), juce::Decibels::gainToDecibels (y.getRMSLevel (0, 0, y.getNumSamples()) / b.getRMSLevel (0, 0, b.getNumSamples())), y.getMagnitude (0, y.getNumSamples()));
            juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (argv[3]) + juce::String (i) + ".wav")); f.deleteFile(); std::unique_ptr<juce::OutputStream> o = std::make_unique<juce::FileOutputStream> (f); auto w = juce::WavAudioFormat().createWriterFor (o, juce::AudioFormatWriterOptions().withSampleRate (r->sampleRate).withNumChannels (2).withBitsPerSample (32)); check (w != nullptr, "write a wav"); if (w) w->writeFromAudioSampleBuffer (y, 0, y.getNumSamples());
        }
    }
    {   auto p = make(); std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor()); auto shot = [&] (const char* name, float scale) { auto f = dir.getChildFile (juce::String (name) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds(), true, scale), o); };
        umbersteinPose (*ed, 0, 0); shot ("quiet", 1); umbersteinPose (*ed, 0.7f, 4); shot ("playing", 1.6f); set (*p, "air", 3); set (*p, "from", 0); set (*p, "shape", 0); set (*p, "graft", 10); set (*p, "output", -7); set (*p, "listen", 1); umbersteinPose (*ed, 1, 9); shot ("loud", 1);
        set (*p, "bypass", 1); ed->setSize (ed->getWidth() * 2 / 3, ed->getHeight() * 2 / 3); umbersteinPose (*ed, 0, 0); shot ("small", 1); }
    std::printf (fails ? "%d checks failed\n" : "All plugin checks passed\n", fails); return fails ? 1 : 0;
}
