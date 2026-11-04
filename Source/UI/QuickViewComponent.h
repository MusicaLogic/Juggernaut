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

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        QuickViewComponent)
};
