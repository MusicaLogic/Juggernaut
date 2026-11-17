/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ============================================================================== 
*/

#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "../Style/VisualStyle.h"

//struct MeterLookAndFeel : public juce::LookAndFeel_V4 {
//    void drawLinearSliderThumb(juce::Graphics& g, int x, int y, int w, int h,
//                               float /*sliderPos*/, float /*minSliderPos*/, float /*maxSliderPos*/,
//                               const juce::Slider::SliderStyle style, juce::Slider& slider) override
//    {
//        // For a vertical slider, fill the entire region
//        g.setColour(slider.findColour(juce::Slider::trackColourId));
//        g.fillRect(x, y, w, h); // Thumb fills the slot
//    }
//    // Optional: ensure the track is drawn the same way
//    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h,
//                          float sliderPos, float minSliderPos, float maxSliderPos,
//                          const juce::Slider::SliderStyle style, juce::Slider& slider) override
//    {
//        // Draw only the background, not the filled part
//        g.setColour(slider.findColour(juce::Slider::backgroundColourId));
//        g.fillRect(x, y, w, h);
//    }
//};
//
//inline MeterLookAndFeel& getMeterLookAndFeelInstance() {
//    static MeterLookAndFeel instance;
//    return instance;
//}

//============================================================================== 
class HypeClipperComponent
    : public juce::Component,
      private juce::Timer
{
public:
    HypeClipperComponent(
             JuggernautAudioProcessor&, int componentIdx);

    ~HypeClipperComponent() override;

    //==============================================================================
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    //==============================================================================
    JuggernautAudioProcessor& audioProcessor;
    
    // Identifier for position in the chain
    int componentIndex = -1;
    juce::String clipParameterID(const char* suffix) const;

    //==========================================================================
    // Controls

    juce::Slider preSlider;
    juce::Slider biasSlider;
    juce::Slider postSlider;
    juce::Slider tubeSlider;

    juce::ToggleButton lockButton;
    
    // level meters
    juce::Slider inputMeter;
    juce::Slider outputMeter;

    //==========================================================================
    // Attachments

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::SliderAttachment>
        preAttachment;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::SliderAttachment>
        biasAttachment;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::SliderAttachment>
        postAttachment;
    
    std::unique_ptr<
        juce::AudioProcessorValueTreeState::SliderAttachment>
        tubeAttachment;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::ButtonAttachment>
        lockAttachment;

    //==========================================================================
    // Waveform display

    class WaveformComponent
        : public juce::Component
    {
    public:
        explicit WaveformComponent(
            JuggernautAudioProcessor& processor);

        void paint(juce::Graphics&) override;

        void setValues(
            float preDb,
            float bias,
            float postDB);

    private:
        JuggernautAudioProcessor& processor;

        float preDb = 0.0f;
        float bias = 0.0f;
        float postDb = 0.0f;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
            WaveformComponent)
    };

    WaveformComponent waveform;

    //==========================================================================
    // Helpers

    void configureSlider(
        juce::Slider&,
        const juce::String& suffix);
    
    void configureMeter(
        juce::Slider& slider,
        const juce::String& suffix);

    void configureLockButton();

    void updateWaveform();

    void updatePostFromPre();

    float getLockedPost(float preDb) const;

    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HypeClipperComponent)
};
