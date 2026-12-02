/*
  ==============================================================================

    QuickViewComponent.h
    Created: 4 Nov 2026 10:36:06am
    Author:  Maximos Kaliakatsos-Papakostas

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "../Style/VisualStyle.h"
#include "TouchBand.h"

#include <array>
#include <functional>
#include <cmath>

namespace Juggernaut{

class VisualizationMeter : public juce::Component
{
    public:
    void setValue(float newValue)
    {
        newValue = juce::jlimit(0.0f, 1.0f, newValue);
        
        if (std::abs(value - newValue) > 0.001f)
        {
            value = newValue;
            repaint();
        }
    }
    
    void setHighlighted(bool shouldHighlight)
    {
        if (highlighted != shouldHighlight)
        {
            highlighted = shouldHighlight;
            repaint();
        }
    }
    
    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat().reduced(1.0f);
        
        const auto trackColour =
        VisualStyle::Palette::orange.dim.withAlpha(
                                                   highlighted ? 0.45f : 0.16f);
        
        const auto fillColour =
        VisualStyle::Palette::orange.highlight.withAlpha(
                                                         highlighted ? 1.0f : 0.45f);
        
        g.setColour(trackColour);
        g.fillRoundedRectangle(bounds, 2.0f);
        
        const float fillHeight = bounds.getHeight() * value;
        
        auto fill = bounds.withTop(
                                   bounds.getBottom() - fillHeight);
        
        g.setColour(fillColour);
        g.fillRoundedRectangle(fill, 2.0f);
    }
    
    private:
    float value = 0.5f;
    bool highlighted = false;
};

class QuickViewComponent final : public juce::Component
{
    public:
    
    enum class Control
    {
        PreLow,
        PreMid,
        PreHigh,
        
        DriveGain,
        DriveBias,
        DriveTube,
        
        PostLow,
        PostMid,
        PostHigh
    };
    
    static constexpr std::size_t numControls = 9;
    
    using GestureStartCallback =
    std::function<void(Control)>;
    
    using GestureChangeCallback =
    std::function<void(Control, float)>;
    
    using GestureEndCallback =
    std::function<void(Control)>;
    
    QuickViewComponent();
    
    void setGestureCallbacks(
                             GestureStartCallback onStart,
                             GestureChangeCallback onChange,
                             GestureEndCallback onEnd);
    
    void paint(juce::Graphics& g) override;
    void resized() override;
    
    // pass / shelf button callbacks
    using FilterButtonCallback =
    std::function<void(
                       std::size_t eqIndex,
                       bool isHigh,
                       bool shouldPass)>;
    
    void setFilterButtonCallback(FilterButtonCallback callback);
    
    void setFilterButtonState(
                              std::size_t eqIndex,
                              bool isHigh,
                              bool isPass);
    
    void setVisualizationValue(
                               Control control,
                               float value);
    
    void setControlHighlighted(
                               Control control,
                               bool highlighted);
    
    private:
    
    static constexpr std::array<const char*, 9> controlNames
    {
        "Low",
        "Mid",
        "High",
        
        "Gain",
        "Bias",
        "Tube",
        
        "Low",
        "Mid",
        "High"
    };
    
    static constexpr std::array<const char*, 3> blockNames
    {
        "PRE",
        "DRIVE",
        "POST"
    };
    
    static constexpr std::array<Control, 9> controls
    {
        Control::PreLow,
        Control::PreMid,
        Control::PreHigh,
        
        Control::DriveGain,
        Control::DriveBias,
        Control::DriveTube,
        
        Control::PostLow,
        Control::PostMid,
        Control::PostHigh
    };
    
    std::array<
    TouchBand,
    numControls> touchBands
    {
        TouchBand(TouchBand::Direction::UpDown),
        TouchBand(TouchBand::Direction::UpDown),
        TouchBand(TouchBand::Direction::UpDown),
        
        TouchBand(TouchBand::Direction::UpDown),
        TouchBand(TouchBand::Direction::UpDown),
        TouchBand(TouchBand::Direction::UpDown),
        
        TouchBand(TouchBand::Direction::UpDown),
        TouchBand(TouchBand::Direction::UpDown),
        TouchBand(TouchBand::Direction::UpDown)
    };
    
    std::array<juce::Label, numControls> labels;
    std::array<juce::Label, 3> blockLabels;
    
    GestureStartCallback gestureStartCallback;
    GestureChangeCallback gestureChangeCallback;
    GestureEndCallback gestureEndCallback;
    
    void configureLabel(
                        juce::Label& label,
                        const juce::String& text,
                        bool isBlockLabel);
    
    // shelf / pass buttons
    std::array<juce::TextButton, 6> filterButtons;
    std::array<bool, 6> filterPassStates {};
    
    // visualization meters
    std::array<VisualizationMeter, numControls> meters;
    
    // callback member
    FilterButtonCallback filterButtonCallback;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
                                                 QuickViewComponent)
};

}
