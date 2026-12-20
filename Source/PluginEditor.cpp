#include "PluginEditor.h"

HuntericeGPEditor::HuntericeGPEditor (HuntericeGPProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    const auto savedSize = processor.getLastEditorSize();
    setResizable (true, true);
    setResizeLimits (660, 400, 1520, 920);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio (760.0 / 460.0);
    setSize (savedSize.x, savedSize.y);

    titleLabel.setText ("HUNTERICE RECORDS - GBDV 2", juce::dontSendNotification);
    titleLabel.setJustificationType (juce::Justification::centred);
    titleLabel.setColour (juce::Label::textColourId, juce::Colour (0xfff0f0f0));
    addAndMakeVisible (titleLabel);

    auto setup = [this] (juce::Slider& s, juce::Label& l, const juce::String& name)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 82, 22);
        s.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffd49b48));
        s.setColour (juce::Slider::thumbColourId, juce::Colour (0xfff3c878));
        s.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff555555));
        l.setText (name, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, juce::Colour (0xffd9d9d9));
        addAndMakeVisible (s); addAndMakeVisible (l);
    };
    setup (inputSlider, inputLabel, "INPUT TRIM");
    setup (outputSlider, outputLabel, "MASTER");
    setup (balanceSlider, balanceLabel, "STEREO BALANCE");
    balanceSlider.setRange (-100.0, 100.0, 0.1);
    balanceSlider.setTextValueSuffix (" %");
    balanceAttachment = std::make_unique<SliderAttachment> (processor.parameters, "stereoBalance", balanceSlider);
    inputAttachment = std::make_unique<SliderAttachment> (processor.parameters, "inputGain", inputSlider);
    outputAttachment = std::make_unique<SliderAttachment> (processor.parameters, "outputGain", outputSlider);

    polarityButton.setClickingTogglesState (true);
    polarityButton.setColour (juce::ToggleButton::textColourId, juce::Colours::white);
    polarityButton.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffd49b48));
    addAndMakeVisible (polarityButton);
    polarityAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "polarityInvert", polarityButton);
}

void HuntericeGPEditor::paint (juce::Graphics& g)
{
    const auto scale = static_cast<float> (getWidth()) / 760.0f;
    g.fillAll (juce::Colour (0xff111315));
    auto panel = getLocalBounds().reduced (juce::roundToInt (18.0f * scale));
    g.setColour (juce::Colour (0xff25292d)); g.fillRoundedRectangle (panel.toFloat(), 14.0f * scale);
    g.setColour (juce::Colour (0xff9a7138)); g.drawRoundedRectangle (panel.toFloat(), 14.0f * scale, 1.5f * scale);
    g.setColour (juce::Colour (0xffd49b48));
    g.fillRoundedRectangle (juce::Rectangle<float> (static_cast<float> (panel.getX()), static_cast<float> (panel.getY()),
        static_cast<float> (panel.getWidth()), 5.0f * scale), 2.0f * scale);
    g.setColour (juce::Colour (0xff8e969d)); g.setFont (12.0f * scale);
    g.drawFittedText ("UNIVERSAL AUDIO MULTI-PROCESSOR  |  STAGE 2 FOUNDATION",
        juce::roundToInt (30.0f * scale), getHeight() - juce::roundToInt (42.0f * scale),
        getWidth() - juce::roundToInt (60.0f * scale), juce::roundToInt (20.0f * scale), juce::Justification::centred, 1);
}
void HuntericeGPEditor::resized()
{
    const auto scale = static_cast<float> (getWidth()) / 760.0f;
    const auto s = [scale] (int v) { return juce::roundToInt (v * scale); };
    titleLabel.setFont (juce::Font (juce::FontOptions (s (25) * 1.0f, juce::Font::bold)));
    titleLabel.setBounds (s (34), s (28), s (692), s (70));
    constexpr int knobWidth = 160, gap = 30;
    const int startX = (760 - (knobWidth * 3 + gap * 2)) / 2;
    inputLabel.setBounds (s (startX), s (108), s (knobWidth), s (25));
    outputLabel.setBounds (s (startX + knobWidth + gap), s (108), s (knobWidth), s (25));
    balanceLabel.setBounds (s (startX + (knobWidth + gap) * 2), s (108), s (knobWidth), s (25));
    inputSlider.setBounds (s (startX), s (140), s (knobWidth), s (190));
    outputSlider.setBounds (s (startX + knobWidth + gap), s (140), s (knobWidth), s (190));
    balanceSlider.setBounds (s (startX + (knobWidth + gap) * 2), s (140), s (knobWidth), s (190));
    polarityButton.setBounds (s (250), s (345), s (260), s (34));
    processor.setLastEditorSize (getWidth(), getHeight());
}
