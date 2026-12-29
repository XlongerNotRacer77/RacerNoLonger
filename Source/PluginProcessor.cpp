#include "PluginProcessor.h"
#include "PluginEditor.h"

RacerProcessor::RacerProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout RacerProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto add = [&] (const char* id, const char* name)
    {
        p.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name,
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
    };
    add ("reverb", "Reverb");
    add ("chop",   "Chop");
    add ("delay",  "Delay");
    add ("high",   "High Voice");
    add ("low",    "Low Voice");
    return { p.begin(), p.end() };
}

bool RacerProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == l.getMainInputChannelSet()
        && (l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
         || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono());
}

float RacerProcessor::PitchShifter::process (float in, float ratio)
{
    const int size = buf.getNumSamples();
    auto* d = buf.getWritePointer (0);
    d[write] = in;

    const float win = (float) size;
    phase += (1.0f - ratio);
    while (phase < 0.0f) phase += win;
    while (phase >= win) phase -= win;

    auto tap = [&] (float ph)
    {
        float pos = (float) write - ph;
        while (pos < 0.0f) pos += win;
        int i0 = (int) pos % size;
        int i1 = (i0 + 1) % size;
        float fr = pos - std::floor (pos);
        return d[i0] * (1.0f - fr) + d[i1] * fr;
    };

    float ph2 = phase + win * 0.5f;
    if (ph2 >= win) ph2 -= win;

    float g1 = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * phase / win);
    float g2 = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * ph2 / win);

    float out = tap (phase) * g1 + tap (ph2) * g2;
    write = (write + 1) % size;
    return out;
}

void RacerProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    reverb.prepare (spec);
    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = 0.45f;
    rp.damping = 0.6f;
    rp.wetLevel = 1.0f;
    rp.dryLevel = 0.0f;
    rp.width = 1.0f;
    reverb.setParameters (rp);

    delayBuffer.setSize (2, (int) (sampleRate * 2.0));
    delayBuffer.clear();
    delayWrite = 0;

    chopBuffer.setSize (2, 1);
    chopCounter = 0;

    const int shiftSize = (int) (sampleRate * 0.05); // окно 50 мс
    for (int c = 0; c < 2; ++c)
    {
        highShift[c].prepare (shiftSize);
        lowShift[c].prepare (shiftSize);
    }
}

void RacerProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int n = buffer.getNumSamples();

    const float revAmt   = *apvts.getRawParameterValue ("reverb");
    const float chopAmt  = *apvts.getRawParameterValue ("chop");
    const float delayAmt = *apvts.getRawParameterValue ("delay");
    const float highAmt  = *apvts.getRawParameterValue ("high");
    const float lowAmt   = *apvts.getRawParameterValue ("low");

    const float highRatio = std::pow (2.0f,  7.0f / 12.0f); // плюс 7 полутонов
    const float lowRatio  = std::pow (2.0f, -5.0f / 12.0f); // минус 5 полутонов

    // копия сухого сигнала для реверберации
    juce::AudioBuffer<float> wet (numCh, n);
    for (int c = 0; c < numCh; ++c)
        wet.copyFrom (c, 0, buffer, c, 0, n);

    juce::dsp::AudioBlock<float> block (wet);
    juce::dsp::ProcessContextReplacing<float> ctx (block);
    reverb.process (ctx);

    const int delaySamples = (int) (sr * 0.25);      // 250 мс
    const int chopPeriod   = (int) (sr * 0.125);     // 125 мс
    const int delayLen     = delayBuffer.getNumSamples();

    for (int i = 0; i < n; ++i)
    {
        // чоп: ритмичное включение и выключение с короткими фронтами
        const float pos = (float) (chopCounter % chopPeriod) / (float) chopPeriod;
        float gate = pos < 0.5f ? 1.0f : 0.0f;
        const float edge = 0.04f;
        if (pos < edge) gate = pos / edge;
        else if (pos > 0.5f - edge && pos < 0.5f) gate = (0.5f - pos) / edge;
        ++chopCounter;

        for (int c = 0; c < numCh; ++c)
        {
            float* ch = buffer.getWritePointer (c);
            const float dry = ch[i];

            // дилей
            int rp = delayWrite - delaySamples;
            if (rp < 0) rp += delayLen;
            const float delayed = delayBuffer.getSample (c, rp);
            delayBuffer.setSample (c, delayWrite, dry + delayed * 0.35f);

            const float hi = highShift[c].process (dry, highRatio);
            const float lo = lowShift[c].process (dry, lowRatio);

            // чоп подмешивается как прерывистая копия сигнала
            const float chopped = dry * gate;

            float out = dry
                      + wet.getSample (c, i) * revAmt * 0.6f
                      + chopped * chopAmt
                      + delayed * delayAmt
                      + hi * highAmt
                      + lo * lowAmt;

            ch[i] = juce::jlimit (-1.0f, 1.0f, out);
        }
        delayWrite = (delayWrite + 1) % delayLen;
    }
}

juce::AudioProcessorEditor* RacerProcessor::createEditor()
{
    return new RacerEditor (*this);
}

void RacerProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void RacerProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new RacerProcessor();
}
