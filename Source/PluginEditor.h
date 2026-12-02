/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Style/VisualStyle.h"
#include "UI/ParaNormalComponent.h"
#include "UI/HypeClipperComponent.h"
#include "UI/QuickViewComponent.h"
#include "UI/QuickParameterMapper.h"
#include <array>
#include <cmath>

namespace Juggernaut{

//==============================================================================
/**
 */
class JuggernautAudioProcessorEditor  : public juce::AudioProcessorEditor
{
    public:
    JuggernautAudioProcessorEditor (JuggernautAudioProcessor&);
    ~JuggernautAudioProcessorEditor() override;
    
    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    
    private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    JuggernautAudioProcessor& audioProcessor;
    
    //==========================================================================
    // Upper navigation
    
    juce::TextButton quickButton;
    
    std::array<juce::TextButton, 5> chainButtons;
    
    juce::Label inputLabel;
    juce::Label outputLabel;
    
    //==========================================================================
    // Lower component area
    
    // Panel for component UIs
    class LowerPanelComponent;
    std::unique_ptr<LowerPanelComponent> lowerPanel;
    
    //==========================================================================
    void configureNavigationButton(
                                   juce::TextButton& button,
                                   const juce::String& text);
    
    void showComponent(int index);
    
    //==========================================================================
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JuggernautAudioProcessorEditor)
};

}
