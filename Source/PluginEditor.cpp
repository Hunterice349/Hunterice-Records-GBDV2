#include "PluginEditor.h"

HuntericeGPEditor::HuntericeGPEditor (HuntericeGPProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    const auto savedSize = processor.getLastEditorSize();
    setResizable (true, true);
    setResizeLimits (660, 400, 1520, 920);
    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio (760.0 / 460.0);
    setSize (savedSize.x, savedSize.y);

    titleLabel.setText ("HUNTERICE RECORDS - GBDV 2", juce::dontSendNotification);
    titleLabel.setJustificationType (juce::Justification::centred);
    titleLabel.setColour (juce::Label::textColourId, juce::Colour (0xfff0f0f0));
    addAndMakeVisible (titleLabel);

    auto setupSlider = [this] (juce::Slider& slider, juce::Label& label, const juce::String& text)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                    juce::MathConstants<float>::pi * 2.8f, true);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 82, 22);
        slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffd49b48));
        slider.setColour (juce::Slider::thumbColourId, juce::Colour (0xfff3c878));
        slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff555555));
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, juce::Colour (0xffd9d9d9));
        addAndMakeVisible (slider);
        addAndMakeVisible (label);
    };

    setupSlider (inputSlider, inputLabel, "INPUT TRIM");
    setupSlider (outputSlider, outputLabel, "MASTER");
    inputAttachment = std::make_unique<SliderAttachment> (processor.parameters, "inputGain", inputSlider);
    outputAttachment = std::make_unique<SliderAttachment> (processor.parameters, "outputGain", outputSlider);
}

void HuntericeGPEditor::paint (juce::Graphics& g)
{
    const auto scale = static_cast<float> (getWidth()) / 760.0f;
    g.fillAll (juce::Colour (0xff111315));
    auto panel = getLocalBounds().reduced (juce::roundToInt (18.0f * scale));
    g.setColour (juce::Colour (0xff25292d));
    g.fillRoundedRectangle (panel.toFloat(), 14.0f * scale);
    g.setColour (juce::Colour (0xff9a7138));
    g.drawRoundedRectangle (panel.toFloat(), 14.0f * scale, 1.5f * scale);
    g.setColour (juce::Colour (0xffd49b48));
    g.fillRoundedRectangle (juce::Rectangle<float> (static_cast<float> (panel.getX()),
                                                    static_cast<float> (panel.getY()),
                                                    static_cast<float> (panel.getWidth()),
                                                    5.0f * scale), 2.0f * scale);
    g.setColour (juce::Colour (0xff8e969d));
    g.setFont (12.0f * scale);
    g.drawFittedText ("UNIVERSAL AUDIO MULTI-PROCESSOR  |  STAGE 2 FOUNDATION",
                      juce::roundToInt (30.0f * scale), getHeight() - juce::roundToInt (42.0f * scale),
                      getWidth() - juce::roundToInt (60.0f * scale),
                      juce::roundToInt (20.0f * scale), juce::Justification::centred, 1);
}

void HuntericeGPEditor::resized()
{
    const auto scale = static_cast<float> (getWidth()) / 760.0f;
    const auto scaled = [scale] (int value) { return juce::roundToInt (value * scale); };

    titleLabel.setFont (juce::Font (juce::FontOptions (scaled (25) * 1.0f, juce::Font::bold)));
    titleLabel.setBounds (scaled (34), scaled (34), scaled (692), scaled (76));

    constexpr int knobWidth = 180;
    constexpr int gap = 70;
    const int startX = (760 - (knobWidth * 2 + gap)) / 2;
    const int knobY = 122;
    inputSlider.setBounds (scaled (startX), scaled (knobY), scaled (knobWidth), scaled (190));
    outputSlider.setBounds (scaled (startX + knobWidth + gap), scaled (knobY),
                            scaled (knobWidth), scaled (190));
    inputLabel.setBounds (inputSlider.getX(), inputSlider.getBottom() - scaled (2),
                          inputSlider.getWidth(), scaled (28));
    outputLabel.setBounds (outputSlider.getX(), outputSlider.getBottom() - scaled (2),
                           outputSlider.getWidth(), scaled (28));

    processor.setLastEditorSize (getWidth(), getHeight());
}
