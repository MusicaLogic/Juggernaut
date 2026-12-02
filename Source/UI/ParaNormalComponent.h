/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "EQDrawingArea.h"
#include "TouchBand.h"
#include "BandSelector.h"
#include "../State/EQState.h"

namespace Juggernaut{

//==============================================================================
/**
 */
class ParaNormalComponent  : public juce::Component,
public juce::ChangeListener
{
    public:
    static constexpr int numBands = 3;
    
    ParaNormalComponent(
                        JuggernautAudioProcessor&, int componentIdx);
    ~ParaNormalComponent() override;
    
    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    
    // listen to processor for loading saved states
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    
    private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    JuggernautAudioProcessor& audioProcessor;
    
    // Identifier for position in the chain
    int componentIndex = -1;
    
    //==============================================================
    // UI components
    //==============================================================
    
    EQDrawingArea eqDrawingArea;
    
    TouchBand qBand {
        TouchBand::Direction::UpDown
    };
    
    TouchBand gainBand {
        TouchBand::Direction::UpDown
    };
    
    TouchBand frequencyBand {
        TouchBand::Direction::LeftRight
    };
    
    //    BandSelector bandSelector;
    
    juce::TextButton resetButton;
    void configure_resetButton();
    
    juce::TextButton shelfPassButton;
    void configure_shelfPassButton();
    void updateShelfPassButton();
    void toggleShelfPass();
    
    const VisualStyle::ColorSet& colourSet = VisualStyle::Palette::orange;
    
    
    
    //==============================================================
    // EQ state
    //==============================================================
    
    int selectedBand = 1;
    
    EQState eqState;
    
    float qAtGestureStart = 0.707f;
    float gainAtGestureStart = 0.0f;
    float frequencyAtGestureStart = 1000.0f;
    
    // UI communication
    void setupCallbacks();
    
    void setSelectedBand(int band);
    
    //==============================================================
    // Interaction
    //==============================================================
    
    void handleQGesture(float amount);
    void handleGainGesture(float amount);
    void handleFrequencyGesture(float amount);
    
    void resetEQ();
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParaNormalComponent)
};

}
