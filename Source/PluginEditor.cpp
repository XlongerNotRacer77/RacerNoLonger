#include "PluginEditor.h"

void VintageKnobLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                        float pos, float startAngle, float endAngle,
                                        juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
    const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    // тень
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillEllipse (c.x - r + 3.0f, c.y - r + 5.0f, r * 2.0f, r * 2.0f);

    // латунное кольцо
    juce::ColourGradient ring (juce::Colour (0xffb08d57), c.x - r, c.y - r,
                               juce::Colour (0xff4a3417), c.x + r, c.y + r, false);
    g.setGradientFill (ring);
    g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);

    // тело ручки
    const float rb = r * 0.82f;
    juce::ColourGradient body (juce::Colour (0xff3a2a22), c.x - rb, c.y - rb,
                               juce::Colour (0xff120c0a), c.x + rb, c.y + rb, false);
    g.setGradientFill (body);
    g.fillEllipse (c.x - rb, c.y - rb, rb * 2.0f, rb * 2.0f);

    // насечки по краю
    g.setColour (juce::Colour (0xff6b5336));
    for (int i = 0; i < 36; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / 36.0f;
        juce::Line<float> l (c.x + std::cos (a) * rb * 0.9f, c.y + std::sin (a) * rb * 0.9f,
                             c.x + std::cos (a) * rb,        c.y + std::sin (a) * rb);
        g.drawLine (l, 1.0f);
    }

    // потёртости
    juce::Random rnd (7);
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    for (int i = 0; i < 25; ++i)
    {
        const float a = rnd.nextFloat() * juce::MathConstants<float>::twoPi;
        const float d = rnd.nextFloat() * rb * 0.8f;
        g.fillEllipse (c.x + std::cos (a) * d, c.y + std::sin (a) * d, 2.0f, 2.0f);
    }

    // указатель
    juce::Path p;
    p.addRoundedRectangle (-2.0f, -rb * 0.85f, 4.0f, rb * 0.45f, 1.5f);
    g.setColour (juce::Colour (0xffd9c28a));
    g.fillPath (p, juce::AffineTransform::rotation (angle).translated (c.x, c.y));

    // центральный винт
    g.setColour (juce::Colour (0xff8a6d3b));
    g.fillEllipse (c.x - 4.0f, c.y - 4.0f, 8.0f, 8.0f);
}

RacerEditor::RacerEditor (RacerProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    auto setup = [&] (juce::Slider& s, juce::Label& l, const char* text,
                      const char* id, std::unique_ptr<Attach>& a)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setLookAndFeel (&look);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                               juce::MathConstants<float>::pi * 2.8f, true);
        addAndMakeVisible (s);

        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, juce::Colour (0xffd9c28a));
        l.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
        addAndMakeVisible (l);

        a = std::make_unique<Attach> (proc.apvts, id, s);
    };

    setup (reverbKnob, reverbLbl, "REVERB", "reverb", aReverb);
    setup (chopKnob,   chopLbl,   "CHOP",   "chop",   aChop);
    setup (delayKnob,  delayLbl,  "DELAY",  "delay",  aDelay);
    setup (highKnob,   highLbl,   "HIGH",   "high",   aHigh);
    setup (lowKnob,    lowLbl,    "LOW",    "low",    aLow);

    setSize (700, 320);
}

RacerEditor::~RacerEditor()
{
    for (auto* s : { &reverbKnob, &chopKnob, &delayKnob, &highKnob, &lowKnob })
        s->setLookAndFeel (nullptr);
}

void RacerEditor::buildBackground (int w, int h)
{
    background = juce::Image (juce::Image::ARGB, w, h, true);
    juce::Graphics g (background);

    // чёрно-бордовый градиент с отливом
    juce::ColourGradient grad (juce::Colour (0xff1a0508), 0.0f, 0.0f,
                               juce::Colour (0xff0a0204), (float) w, (float) h, false);
    grad.addColour (0.35, juce::Colour (0xff4a0f1a));
    grad.addColour (0.65, juce::Colour (0xff2a070d));
    g.setGradientFill (grad);
    g.fillAll();

    // грубое зерно и царапины
    juce::Random rnd (42);
    for (int i = 0; i < 4000; ++i)
    {
        g.setColour (juce::Colours::white.withAlpha (rnd.nextFloat() * 0.05f));
        g.fillRect (rnd.nextInt (w), rnd.nextInt (h), 1, 1);
    }
    for (int i = 0; i < 40; ++i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        const float x1 = rnd.nextFloat() * (float) w, y1 = rnd.nextFloat() * (float) h;
        g.drawLine (x1, y1, x1 + rnd.nextFloat() * 40.0f - 20.0f,
                            y1 + rnd.nextFloat() * 40.0f - 20.0f, 0.6f);
    }

    // виньетка
    juce::ColourGradient vig (juce::Colours::transparentBlack, (float) w * 0.5f, (float) h * 0.5f,
                              juce::Colours::black.withAlpha (0.65f), 0.0f, 0.0f, true);
    g.setGradientFill (vig);
    g.fillAll();

    // рамка и заклёпки по углам
    g.setColour (juce::Colour (0xff8a6d3b).withAlpha (0.7f));
    g.drawRect (8, 8, w - 16, h - 16, 2);
    for (auto pt : { juce::Point<int> (18, 18), { w - 18, 18 }, { 18, h - 18 }, { w - 18, h - 18 } })
    {
        g.setColour (juce::Colour (0xff6b5336));
        g.fillEllipse ((float) pt.x - 5.0f, (float) pt.y - 5.0f, 10.0f, 10.0f);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawLine ((float) pt.x - 3.0f, (float) pt.y, (float) pt.x + 3.0f, (float) pt.y, 1.0f);
    }
}

void RacerEditor::paint (juce::Graphics& g)
{
    if (background.isNull() || background.getWidth() != getWidth() || background.getHeight() != getHeight())
        buildBackground (getWidth(), getHeight());

    g.drawImageAt (background, 0, 0);

    g.setColour (juce::Colour (0xffd9c28a));
    g.setFont (juce::Font (juce::FontOptions (34.0f, juce::Font::bold | juce::Font::italic)));
    g.drawText ("Racer no longer", 0, 28, getWidth(), 44, juce::Justification::centred);

    g.setColour (juce::Colour (0xff8a6d3b));
    g.drawLine (120.0f, 78.0f, (float) getWidth() - 120.0f, 78.0f, 1.0f);
}

void RacerEditor::resized()
{
    const int knobSize = 100;
    const int gap = (getWidth() - 5 * knobSize) / 6;
    const int y = 110;
    int x = gap;

    for (auto [k, l] : { std::pair<juce::Slider*, juce::Label*> { &reverbKnob, &reverbLbl },
                         { &chopKnob, &chopLbl }, { &delayKnob, &delayLbl },
                         { &highKnob, &highLbl }, { &lowKnob,   &lowLbl } })
    {
        k->setBounds (x, y, knobSize, knobSize);
        l->setBounds (x, y + knobSize + 10, knobSize, 24);
        x += knobSize + gap;
    }
}
