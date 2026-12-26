#pragma once
#include "UmbersteinDsp.h"
#include "../common/bookends/Bookends.h"
#include <juce_audio_utils/juce_audio_utils.h>

class UmbersteinProcessor final : public juce::AudioProcessor
{
public:
    UmbersteinProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Umberstein"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    static juce::StringArray presetNames();
    void applyPreset (int);

    juce::AudioProcessorValueTreeState apvts;
    umberfield::Bookends bookends { *this, apvts };              // the booster and Fetzer Valve, around the whole plugin
    std::atomic<float> loudest { 0.0f };                         // the highest peak of what is added, since the picture last asked

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    umberstein::Settings settings() const;
    void outside();                                              // listen, output and bypass, for the engine
    umberstein::Engine engine; std::array<std::atomic<float>*, 10> value {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UmbersteinProcessor)
};
void umbersteinPose (juce::AudioProcessorEditor&, float level, int beat);        // holds the picture still, for the test that draws it
