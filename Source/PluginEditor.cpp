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

    auto setupLinear = [this] (juce::Slider& slider, juce::Label& label, const juce::String& name,
                               const juce::String& suffix, double min, double max, double step)
    {
        slider.setSliderStyle (juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 18);
        slider.setRange (min, max, step);
        slider.setTextValueSuffix (suffix);
        slider.setColour (juce::Slider::trackColourId, juce::Colour (0xffd49b48));
        slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff555555));
        label.setText (name, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, juce::Colour (0xffd9d9d9));
        addAndMakeVisible (slider); addAndMakeVisible (label);
    };
    setupLinear (gateThresholdSlider, gateLabel, "GATE THRESHOLD", " dB", -80.0, 0.0, 0.1);
    gateThresholdAttachment = std::make_unique<SliderAttachment> (processor.parameters, "gateThreshold", gateThresholdSlider);
    setupLinear (compThresholdSlider, compThresholdLabel, "COMP THRESH", " dB", -60.0, 0.0, 0.1);
    setupLinear (compRatioSlider, compRatioLabel, "RATIO", ":1", 1.0, 20.0, 0.1);
    setupLinear (compAttackSlider, compAttackLabel, "ATTACK", " ms", 0.1, 100.0, 0.1);
    setupLinear (compReleaseSlider, compReleaseLabel, "RELEASE", " ms", 10.0, 1000.0, 1.0);
    setupLinear (compMakeupSlider, compMakeupLabel, "MAKEUP", " dB", -12.0, 24.0, 0.1);
    compThresholdAttachment = std::make_unique<SliderAttachment> (processor.parameters, "compressorThreshold", compThresholdSlider);
    compRatioAttachment = std::make_unique<SliderAttachment> (processor.parameters, "compressorRatio", compRatioSlider);
    compAttackAttachment = std::make_unique<SliderAttachment> (processor.parameters, "compressorAttack", compAttackSlider);
    compReleaseAttachment = std::make_unique<SliderAttachment> (processor.parameters, "compressorRelease", compReleaseSlider);
    compMakeupAttachment = std::make_unique<SliderAttachment> (processor.parameters, "compressorMakeup", compMakeupSlider);

    auto setupButton = [this] (juce::ToggleButton& button, const juce::String& text)
    {
        button.setButtonText (text);
        button.setClickingTogglesState (true);
        button.setColour (juce::ToggleButton::textColourId, juce::Colours::white);
        button.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffd49b48));
        addAndMakeVisible (button);
    };
    setupButton (polarityButton, "POLARITY INVERT");
    setupButton (gateButton, "GATE ENABLE");
    setupButton (compButton, "COMPRESSOR ENABLE");
    polarityAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "polarityInvert", polarityButton);
    gateAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "gateEnabled", gateButton);
    compAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "compressorEnabled", compButton);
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
    g.drawFittedText ("UNIVERSAL AUDIO MULTI-PROCESSOR  |  DYNAMICS STAGE",
        juce::roundToInt (30.0f * scale), getHeight() - juce::roundToInt (42.0f * scale),
        getWidth() - juce::roundToInt (60.0f * scale), juce::roundToInt (20.0f * scale), juce::Justification::centred, 1);
}
void HuntericeGPEditor::resized()
{
    const auto scale = static_cast<float> (getWidth()) / 760.0f;
    const auto s = [scale] (int v) { return juce::roundToInt (v * scale); };
    titleLabel.setFont (juce::Font (juce::FontOptions (s (25) * 1.0f, juce::Font::bold)));
    titleLabel.setBounds (s (34), s (18), s (692), s (54));
    constexpr int knobWidth = 160, gap = 30;
    const int startX = (760 - (knobWidth * 3 + gap * 2)) / 2;
    inputLabel.setBounds (s (startX), s (78), s (knobWidth), s (22));
    outputLabel.setBounds (s (startX + knobWidth + gap), s (78), s (knobWidth), s (22));
    balanceLabel.setBounds (s (startX + (knobWidth + gap) * 2), s (78), s (knobWidth), s (22));
    inputSlider.setBounds (s (startX), s (104), s (knobWidth), s (165));
    outputSlider.setBounds (s (startX + knobWidth + gap), s (104), s (knobWidth), s (165));
    balanceSlider.setBounds (s (startX + (knobWidth + gap) * 2), s (104), s (knobWidth), s (165));
    polarityButton.setBounds (s (30), s (278), s (220), s (30));
    gateButton.setBounds (s (270), s (278), s (210), s (30));
    compButton.setBounds (s (500), s (278), s (230), s (30));
    gateLabel.setBounds (s (100), s (312), s (160), s (20));
    gateThresholdSlider.setBounds (s (270), s (308), s (390), s (30));
    juce::Slider* sliders[] = { &compThresholdSlider, &compRatioSlider, &compAttackSlider, &compReleaseSlider, &compMakeupSlider };
    juce::Label* labels[] = { &compThresholdLabel, &compRatioLabel, &compAttackLabel, &compReleaseLabel, &compMakeupLabel };
    const juce::String names[] = { "COMP THRESH", "RATIO", "ATTACK", "RELEASE", "MAKEUP" };
    for (int i = 0; i < 5; ++i)
    {
        const int x = 24 + i * 144;
        labels[i]->setBounds (s (x), s (345), s (136), s (18));
        sliders[i]->setBounds (s (x), s (364), s (136), s (48));
    }
    processor.setLastEditorSize (getWidth(), getHeight());
}
