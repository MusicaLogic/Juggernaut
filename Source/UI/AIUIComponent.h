#pragma once

#include <JuceHeader.h>
#include "../Style/VisualStyle.h"
#include <array>
#include <functional>
#include <memory>

namespace Juggernaut{

// A small, model-agnostic four-control UI.
// The callback receives four normalized values in [0, 1].
class AIUIComponent final : public juce::Component
{
public:
    using Knobs = std::array<float, 4>;
    using ChangeCallback = std::function<void(const Knobs&)>;
    
    explicit AIUIComponent(ChangeCallback onChange = {});
    void setChangeCallback(ChangeCallback onChange);
    Knobs getKnobValues() const;
    
    void paint(juce::Graphics& g) override;
    void resized() override;
    
    void attachToAPVTS(
                       juce::AudioProcessorValueTreeState& apvts);
    
private:
    void sliderChanged();
    
    void configureSlider(
                         juce::Slider&,
                         const juce::String& suffix);
    
    std::array<juce::Slider, 4> sliders;
    //    std::array<juce::Label, 4> labels;
    ChangeCallback changeCallback;
    
    using SliderAttachment =
    juce::AudioProcessorValueTreeState::SliderAttachment;
    
    std::array<
    std::unique_ptr<SliderAttachment>,
    4> sliderAttachments;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AIUIComponent)
};

}
