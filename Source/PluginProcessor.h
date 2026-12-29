#pragma once
#include <JuceHeader.h>

class RacerProcessor : public juce::AudioProcessor
{
public:
    RacerProcessor();
    ~RacerProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Racer no longer"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::dsp::Reverb reverb;

    // дилей
    juce::AudioBuffer<float> delayBuffer;
    int delayWrite = 0;

    // чоп
    juce::AudioBuffer<float> chopBuffer;
    int chopCounter = 0;

    // питч-шифтеры (простой метод с двумя читающими головками)
    struct PitchShifter
    {
        juce::AudioBuffer<float> buf;
        int write = 0;
        float phase = 0.0f;
        void prepare (int size) { buf.setSize (1, size); buf.clear(); write = 0; phase = 0.0f; }
        float process (float in, float ratio);
    };
    PitchShifter highShift[2], lowShift[2];

    double sr = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RacerProcessor)
};
