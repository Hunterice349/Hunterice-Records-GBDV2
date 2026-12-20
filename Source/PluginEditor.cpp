#include "PluginEditor.h"

HuntericeGPEditor::HuntericeGPEditor (HuntericeGPProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setSize (760, 460);

    titleLabel.setText ("HUNTERICE RECORDS - GBDV 2", juce::dontSendNotification);
    titleLabel.setJustificationType (juce::Justification::centred);
    titleLabel.setFont (juce::Font (juce::FontOptions (25.0f, juce::Font::bold)));
    titleLabel.setColour (juce::Label::textColourId, juce::Colour (0xfff0f0f0));
    addAndMakeVisible (titleLabel);

    auto setupSlider = [this] (juce::Slider& slider, juce::Label& label, const juce::String& text)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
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

    setupSlider (inputSlider, inputLabel, "INPUT GAIN");
    setupSlider (outputSlider, outputLabel, "OUTPUT GAIN");
    inputAttachment = std::make_unique<SliderAttachment> (processor.parameters, "inputGain", inputSlider);
    outputAttachment = std::make_unique<SliderAttachment> (processor.parameters, "outputGain", outputSlider);
}

void HuntericeGPEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff111315));
    auto panel = getLocalBounds().reduced (18);
    g.setColour (juce::Colour (0xff25292d));
    g.fillRoundedRectangle (panel.toFloat(), 14.0f);
    g.setColour (juce::Colour (0xff9a7138));
    g.drawRoundedRectangle (panel.toFloat(), 14.0f, 1.5f);
    g.setColour (juce::Colour (0xffd49b48));
    g.fillRoundedRectangle (panel.removeFromTop (5).toFloat(), 2.0f);
    g.setColour (juce::Colour (0xff8e969d));
    g.setFont (12.0f);
    g.drawFittedText ("UNIVERSAL AUDIO MULTI-PROCESSOR  |  FOUNDATION BUILD", 30, getHeight() - 42,
                      getWidth() - 60, 20, juce::Justification::centred, 1);
}

void HuntericeGPEditor::resized()
{
    auto area = getLocalBounds().reduced (34);
    titleLabel.setBounds (area.removeFromTop (76));
    auto controls = area.removeFromTop (260);
    const int knobWidth = 180;
    const int gap = 70;
    const int startX = (getWidth() - (knobWidth * 2 + gap)) / 2;
    inputSlider.setBounds (startX, controls.getY() + 12, knobWidth, 190);
    outputSlider.setBounds (startX + knobWidth + gap, controls.getY() + 12, knobWidth, 190);
    inputLabel.setBounds (inputSlider.getX(), inputSlider.getBottom() - 2, knobWidth, 28);
    outputLabel.setBounds (outputSlider.getX(), outputSlider.getBottom() - 2, knobWidth, 28);
}
