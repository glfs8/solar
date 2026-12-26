#pragma once
#include "Remoto.h"

class SolarProcessor : public juce::AudioProcessor, private juce::Timer, private juce::MidiInputCallback
{
public:
    SolarProcessor();
    ~SolarProcessor() override;
    void prepareToPlay (double sr, int) override { cerebro.prepare (sr); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { auto o = l.getMainOutputChannelSet(); return o == l.getMainInputChannelSet() && (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo()); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Solar"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    Cerebro cerebro; Remoto remoto { cerebro };
    std::atomic<int> width { 1040 };
private:
    void timerCallback() override;
    void handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage&) override;
    std::vector<std::unique_ptr<juce::MidiInput>> inputs; juce::StringArray opened; int turn = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SolarProcessor)
};
