#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// потёртая винтажная ручка, рисуется кодом
class VintageKnobLook : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                           float pos, float startAngle, float endAngle,
                           juce::Slider&) override;
};

class RacerEditor : public juce::AudioProcessorEditor
{
public:
    explicit RacerEditor (RacerProcessor&);
    ~RacerEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    RacerProcessor& proc;
    VintageKnobLook look;

    juce::Slider reverbKnob, chopKnob, delayKnob, highKnob, lowKnob;
    juce::Label  reverbLbl, chopLbl, delayLbl, highLbl, lowLbl;

    using Attach = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attach> aReverb, aChop, aDelay, aHigh, aLow;

    juce::Image background;
    void buildBackground (int w, int h);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RacerEditor)
};
