#include "CompactPedalScreen.h"

const std::vector<CompactPedalScreen::Module>& CompactPedalScreen::getModules()
{
    static const std::vector<Module> modules {
        { "INPUT / OUTPUT", "", { "inputGain", "outputGain", "stereoBalance" } },
        { "OVERDRIVE", "overdriveEnabled", { "overdriveDrive", "overdriveTone", "overdriveMix", "overdriveLevel" } },
        { "DISTORTION", "distortionEnabled", { "distortionDrive", "distortionShape", "distortionTone", "distortionMix", "distortionLevel" } },
        { "FUZZ", "fuzzEnabled", { "fuzzDrive", "fuzzBias", "fuzzTone", "fuzzMix", "fuzzLevel" } },
        { "SATURATION", "saturationEnabled", { "saturationDrive", "saturationWarmth", "saturationMix", "saturationLevel" } },
        { "CHORUS", "chorusEnabled", { "chorusRate", "chorusDepth", "chorusDelay", "chorusMix", "chorusWidth" } },
        { "FLANGER", "flangerEnabled", { "flangerRate", "flangerDepth", "flangerManual", "flangerFeedback", "flangerMix" } },
        { "PHASER", "phaserEnabled", { "phaserRate", "phaserDepth", "phaserCentre", "phaserFeedback", "phaserMix" } },
        { "TREMOLO", "tremoloEnabled", { "tremoloRate", "tremoloDepth", "tremoloShape", "tremoloStereo", "tremoloMix" } },
        { "VIBRATO", "vibratoEnabled", { "vibratoRate", "vibratoDepth", "vibratoStereo", "vibratoMix" } },
        { "TAPE WOW / FLUTTER", "tapeWowEnabled", { "tapeWowRate", "tapeWowDepth", "tapeFlutterRate", "tapeFlutterDepth", "tapeWowStereo", "tapeWowMix" } },
        { "DELAY", "delayEnabled", { "delayTime", "delayFeedback", "delayTone", "delayMix" } },
        { "REVERB", "reverbEnabled", { "reverbDecay", "reverbDamping", "reverbWidth", "reverbMix" } },
        { "PLATE REVERB", "plateEnabled", { "plateDecay", "plateDamping", "plateWidth", "plateMix" } },
        { "HALL REVERB", "hallEnabled", { "hallDecay", "hallDamping", "hallWidth", "hallMix" } },
        { "COMPRESSOR", "compressorEnabled", { "compressorThreshold", "compressorRatio", "compressorAttack", "compressorRelease", "compressorMakeup" } },
        { "THREE-BAND COMP", "multibandEnabled", { "multibandLowCrossover", "multibandHighCrossover", "multibandThreshold", "multibandRatio", "multibandAttack", "multibandRelease", "multibandMix" } },
        { "LIMITER", "limiterEnabled", { "limiterCeiling", "limiterRelease" } },
        { "AUTO FILTER", "autoFilterEnabled", { "autoFilterCutoff", "autoFilterRate", "autoFilterDepth", "autoFilterEnvelope", "autoFilterMix" } },
        { "AUTO WAH", "autoWahEnabled", { "autoWahBase", "autoWahRange", "autoWahSensitivity", "autoWahResonance", "autoWahMix" } },
        { "AUTO PAN", "autoPanEnabled", { "autoPanRate", "autoPanDepth", "autoPanPhase", "autoPanMix" } },
        { "RING MOD", "ringModEnabled", { "ringModRate", "ringModStereo", "ringModMix" } },
        { "BITCRUSHER", "bitcrusherEnabled", { "bitcrusherBits", "bitcrusherRate", "bitcrusherMix" } },
        { "DE-ESSER", "deEsserEnabled", { "deEsserFrequency", "deEsserThreshold", "deEsserAmount" } },
        { "BASS MONO", "bassMonoEnabled", { "bassMonoCutoff", "bassMonoAmount" } },
        { "ROTARY", "rotaryEnabled", { "rotaryLowRate", "rotaryHighRate", "rotaryDepth", "rotaryMix" } },
        { "HARMONIC EXCITER", "exciterEnabled", { "exciterCutoff", "exciterDrive", "exciterWarmth", "exciterMix", "exciterLevel" } }
    };
    return modules;
}

CompactPedalScreen::CompactPedalScreen (juce::AudioProcessorValueTreeState& state)
    : parameters (state)
{
    setOpaque (true);
    heading.setText ("GBDV 2  /  EFFECT CONTROL", juce::dontSendNotification);
    heading.setJustificationType (juce::Justification::centredLeft);
    heading.setColour (juce::Label::textColourId, juce::Colour (0xfff0c477));
    heading.setFont (juce::Font (juce::FontOptions (18.0f, juce::Font::bold)));
    addAndMakeVisible (heading);

    for (int i = 0; i < static_cast<int> (getModules().size()); ++i)
        moduleSelector.addItem (getModules()[static_cast<size_t> (i)].name, i + 1);
    moduleSelector.setSelectedId (1, juce::dontSendNotification);
    moduleSelector.onChange = [this] { selectModule(); };
    moduleSelector.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff20262b));
    moduleSelector.setColour (juce::ComboBox::textColourId, juce::Colours::white);
    moduleSelector.setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff92703e));
    addAndMakeVisible (moduleSelector);

    enableButton.setColour (juce::ToggleButton::textColourId, juce::Colour (0xffe6e6e6));
    addAndMakeVisible (enableButton);

    hint.setText ("Select a real DSP module. Controls write to the original host-automatable parameters.", juce::dontSendNotification);
    hint.setJustificationType (juce::Justification::centred);
    hint.setColour (juce::Label::textColourId, juce::Colour (0xffaeb7bd));
    addAndMakeVisible (hint);

    for (size_t i = 0; i < controls.size(); ++i)
    {
        auto& slider = controls[i];
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                    juce::MathConstants<float>::pi * 2.8f, true);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 82, 20);
        slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffd49b48));
        slider.setColour (juce::Slider::thumbColourId, juce::Colour (0xffffd28a));
        slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff50575d));
        labels[i].setJustificationType (juce::Justification::centred);
        labels[i].setColour (juce::Label::textColourId, juce::Colour (0xffe0e4e7));
        addChildComponent (slider);
        addChildComponent (labels[i]);
    }
    selectModule();
}

void CompactPedalScreen::clearAttachments()
{
    sliderAttachments.clear();
    enableAttachment.reset();
}

void CompactPedalScreen::selectModule()
{
    clearAttachments();
    const int selected = moduleSelector.getSelectedId() - 1;
    if (selected < 0 || selected >= static_cast<int> (getModules().size()))
        return;

    const auto& module = getModules()[static_cast<size_t> (selected)];
    heading.setText (module.name, juce::dontSendNotification);
    const bool hasEnable = module.enableId.isNotEmpty() && parameters.getParameter (module.enableId) != nullptr;
    enableButton.setVisible (hasEnable);
    if (hasEnable)
        enableAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>
            (parameters, module.enableId, enableButton);

    for (size_t i = 0; i < controls.size(); ++i)
    {
        const bool active = i < module.parameterIds.size();
        controls[i].setVisible (active);
        labels[i].setVisible (active);
        if (! active)
            continue;

        const auto& parameterId = module.parameterIds[i];
        auto* parameter = parameters.getParameter (parameterId);
        if (parameter == nullptr)
        {
            controls[i].setVisible (false);
            labels[i].setVisible (false);
            continue;
        }

        controls[i].setRange (parameter->getNormalisableRange().start,
                              parameter->getNormalisableRange().end,
                              parameter->getNormalisableRange().interval);
        controls[i].setTextValueSuffix (parameter->getLabel());
        labels[i].setText (parameter->getName (32), juce::dontSendNotification);
        sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
            (parameters, parameterId, controls[i]));
    }
    resized();
    repaint();
}

void CompactPedalScreen::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff171b1f));
    auto panel = getLocalBounds().toFloat().reduced (2.0f);
    g.setColour (juce::Colour (0xff3a4248));
    g.fillRoundedRectangle (panel, 12.0f);
    g.setColour (juce::Colour (0xffa77b3f));
    g.drawRoundedRectangle (panel, 12.0f, 1.5f);
    g.setColour (juce::Colour (0xff252d33));
    g.fillRoundedRectangle (getLocalBounds().reduced (16, 74).toFloat(), 8.0f);
}

void CompactPedalScreen::resized()
{
    auto area = getLocalBounds().reduced (20);
    heading.setBounds (area.removeFromTop (34));
    area.removeFromTop (10);
    auto top = area.removeFromTop (38);
    moduleSelector.setBounds (top.removeFromLeft (getWidth() * 2 / 3));
    top.removeFromLeft (12);
    enableButton.setBounds (top);
    area.removeFromTop (8);
    hint.setBounds (area.removeFromTop (28));
    area.removeFromTop (8);

    const int columns = 4;
    const int rows = 3;
    const int gapX = 8;
    const int gapY = 4;
    const int cellW = (area.getWidth() - gapX * (columns - 1)) / columns;
    const int cellH = (area.getHeight() - gapY * (rows - 1)) / rows;
    for (size_t i = 0; i < controls.size(); ++i)
    {
        const int row = static_cast<int> (i) / columns;
        const int col = static_cast<int> (i) % columns;
        const int x = area.getX() + col * (cellW + gapX);
        const int y = area.getY() + row * (cellH + gapY);
        labels[i].setBounds (x, y, cellW, 22);
        controls[i].setBounds (x + 2, y + 22, cellW - 4, cellH - 24);
    }
}
