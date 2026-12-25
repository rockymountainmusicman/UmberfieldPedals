// Draws The Bulbs Two to PNG and checks its state, presets and layouts.   TheBulbsTwoCheck <folder> [file.wav ...]
#if BULBS_TWO_PLAIN_PANEL
 #include "../bulbstwo/plain/PluginEditor.h"
#else
 #include "../bulbstwo/PluginEditor.h"
#endif
#include <juce_audio_formats/juce_audio_formats.h>
#include <cstdio>
static int fails = 0;
static void check (bool ok, const juce::String& what) { if (! ok) { std::printf ("FAIL: %s\n", what.toRawUTF8()); ++fails; } }
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "panels"); dir.createDirectory();
    auto tone = [] (int chans, double rate) { juce::AudioBuffer<float> b (chans, 512 * 60); for (int c = 0; c < chans; ++c) for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (c, i, 0.4f * (float) std::sin (juce::MathConstants<double>::twoPi * 220 * i / rate)); return b; };
    auto play = [] (BulbsTwoProcessor& p, juce::AudioBuffer<float> b) { juce::MidiBuffer m; for (int i = 0; i < b.getNumSamples(); i += 512) { juce::AudioBuffer<float> s (b.getArrayOfWritePointers(), b.getNumChannels(), i, juce::jmin (512, b.getNumSamples() - i)); p.processBlock (s, m); } return b; };
    {
        BulbsTwoProcessor a; a.applyPreset (4); juce::MemoryBlock s; a.getStateInformation (s); BulbsTwoProcessor b; b.setStateInformation (s.getData(), (int) s.getSize()); check (b.readTubeParams().tube == bulbs2::EF86 && b.readTubeParams().pentode, "state survives");
    }
    for (int chans : { 1, 2 }) for (double rate : { 44100.0, 96000.0 }) { BulbsTwoProcessor p; p.setPlayConfigDetails (chans, chans, rate, 512); p.prepareToPlay (rate, 512); for (int i = 0; i < p.getNumPresets(); ++i) { p.applyPreset (i); const auto y = play (p, tone (chans, rate)); const float m = y.getMagnitude (chans - 1, 10000, 20000); check (std::isfinite (m) && m > 0.05f && m < 1.3f, p.getPresetName (i)); } }
    BulbsTwoProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512); p.outPeak.store (0.5f); std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
    auto f = dir.getChildFile ("playing.png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.4f), o);
    std::printf (fails ? "%d checks failed\n" : "All plugin checks passed\n", fails); return fails ? 1 : 0;
}
