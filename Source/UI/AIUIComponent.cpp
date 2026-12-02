#include "AIUIComponent.h"

namespace Juggernaut{

AIUIComponent::AIUIComponent(ChangeCallback onChange)
: changeCallback(std::move(onChange))
{
    const std::array<const char*, 4> names
    { "X", "Y", "Z", "W" };
    
    for (std::size_t i = 0; i < sliders.size(); ++i)
    {
        addAndMakeVisible(sliders[i]);
        configureSlider(sliders[i], names[i]);
        sliders[i].onValueChange = [this] { sliderChanged(); };
        sliders[i].setRange(0.0, 1.0, 0.001);
    }
}

void AIUIComponent::attachToAPVTS(
                                  juce::AudioProcessorValueTreeState& apvts)
{
    const std::array<const char*, 4> parameterIDs
    {
        "aiX",
        "aiY",
        "aiZ",
        "aiW"
    };
    
    for (std::size_t i = 0; i < sliders.size(); ++i)
    {
        sliderAttachments[i] =
        std::make_unique<SliderAttachment>(
                                           apvts,
                                           parameterIDs[i],
                                           sliders[i]);
    }
}

void AIUIComponent::setChangeCallback(ChangeCallback onChange)
{
    changeCallback = std::move(onChange);
}

AIUIComponent::Knobs AIUIComponent::getKnobValues() const
{
    Knobs values {};
    for (std::size_t i = 0; i < sliders.size(); ++i)
        values[i] = static_cast<float>(sliders[i].getValue());
    return values;
}

void AIUIComponent::sliderChanged()
{
    if (changeCallback)
        changeCallback(getKnobValues());
}

void AIUIComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().reduced(2).toFloat();
    g.setColour(juce::Colours::black.withAlpha(0.12f));
    g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(juce::Colours::orange.withAlpha(0.65f));
    g.drawRoundedRectangle(bounds, 8.0f, 1.0f);
}

void AIUIComponent::resized()
{
    auto area = getLocalBounds().reduced(12);
    
    const int columnGap = area.getWidth()/27.0f;
    const int rowGap = area.getHeight()/4.0f;
    
    area.removeFromTop(rowGap);
    area.removeFromBottom(rowGap);
    
    area.removeFromLeft(2*columnGap);
    
    for (std::size_t i = 0; i < sliders.size(); ++i)
    {
        sliders[i].setBounds(area.removeFromLeft(5*columnGap));
        area.removeFromLeft(columnGap);
    }
    area.removeFromLeft(columnGap);
    
    //    const int labelHeight = 24;
    //    const int gap = 8;
    //    const int columnWidth = juce::jmax(1, (area.getWidth() - gap * 3) / 4);
    //
    //    for (std::size_t i = 0; i < sliders.size(); ++i)
    //    {
    //        auto column = area.removeFromLeft(columnWidth);
    //        if (i != sliders.size() - 1)
    //            area.removeFromLeft(gap);
    
    //        labels[i].setBounds(column.removeFromTop(labelHeight));
    //        sliders[i].setBounds(column);
    //    }
}

//==============================================================================
void AIUIComponent::configureSlider(
                                    juce::Slider& slider,
                                    const juce::String& suffix)
{
    slider.setSliderStyle(
                          juce::Slider::RotaryVerticalDrag);
    
    slider.setTextBoxStyle(
                           juce::Slider::TextBoxBelow,
                           false,
                           80,
                           20);
    
    //==========================================================================
    // Red visual style
    
    slider.setColour(
                     juce::Slider::textBoxTextColourId,
                     VisualStyle::Palette::orange.highlight);
    
    slider.setColour(
                     juce::Slider::textBoxOutlineColourId,
                     juce::Colours::transparentBlack);
    
    slider.setColour(
                     juce::Slider::rotarySliderFillColourId,
                     VisualStyle::Palette::orange.highlight);
    
    slider.setColour(
                     juce::Slider::rotarySliderOutlineColourId,
                     VisualStyle::Palette::orange.dim);
    
    slider.setColour(
                     juce::Slider::thumbColourId,
                     juce::Colours::transparentBlack);
    
    slider.setTextValueSuffix(
                              suffix.isEmpty()
                              ? juce::String()
                              : " " + suffix);
    
    slider.setNumDecimalPlacesToDisplay(2);
}

}
