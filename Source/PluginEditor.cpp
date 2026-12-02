/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <array>

namespace Juggernaut{

//==============================================================================
// Lower panel
//==============================================================================

class JuggernautAudioProcessorEditor::LowerPanelComponent
: public juce::Component,
private juce::Timer
{
    public:
    
    LowerPanelComponent(
                        JuggernautAudioProcessorEditor& editor)
    : processor(editor),
    
    eqs
    {
        ParaNormalComponent(editor.audioProcessor, 0),
        ParaNormalComponent(editor.audioProcessor, 1),
        ParaNormalComponent(editor.audioProcessor, 2)
    },
    
    hypeClippers
    {
        HypeClipperComponent(editor.audioProcessor, 0),
        HypeClipperComponent(editor.audioProcessor, 1)
    },
    
    quickView(),
    quickMapper(editor.audioProcessor.getAPVTS())
    {
        //======================================================================
        // Add all component editors once.
        //
        // Only one will normally be visible at a time.
        
        for (auto& eq : eqs)
            addAndMakeVisible(eq);
        
        for (auto& clipper : hypeClippers)
            addAndMakeVisible(clipper);
        
        addAndMakeVisible(quickView);
        
        // Start with nothing selected.
        hideAll();
        
        quickView.setGestureCallbacks(
                                      
                                      //==============================================================
                                      // Gesture starts
                                      //==============================================================
                                      
                                      [this](QuickViewComponent::Control control)
                                      {
                                          const auto index =
                                          static_cast<std::size_t>(control);
                                          
                                          quickGestureValues[index] = 0.0f;
                                          quickGestureActive[index] = true;
                                          
                                          lastTimerTimeMs =
                                          juce::Time::getMillisecondCounterHiRes();
                                          
                                          quickMapper.beginGesture(
                                                                   static_cast<QuickParameterMapper::Control>(
                                                                                                              control));
                                      },
                                      
                                      //==============================================================
                                      // Gesture changes
                                      //==============================================================
                                      
                                      [this](
                                             QuickViewComponent::Control control,
                                             float amount)
                                      {
                                          const auto index =
                                          static_cast<std::size_t>(control);
                                          
                                          // Remember the latest TouchBand position.
                                          // The timer will interpret it as a movement speed.
                                          quickGestureValues[index] =
                                          juce::jlimit(-1.0f, 1.0f, amount);
                                      },
                                      
                                      //==============================================================
                                      // Gesture ends
                                      //==============================================================
                                      
                                      [this](QuickViewComponent::Control control)
                                      {
                                          const auto index =
                                          static_cast<std::size_t>(control);
                                          
                                          quickGestureActive[index] = false;
                                          quickGestureValues[index] = 0.0f;
                                          
                                          quickMapper.endGesture(
                                                                 static_cast<QuickParameterMapper::Control>(
                                                                                                            control));
                                      }
                                      );
        
        //      quickView.setGestureCallbacks(
        //
        //          // Gesture starts.
        //          [this](QuickViewComponent::Control control)
        //          {
        //              // Capture the current values of the parameters
        //              // affected by this particular gesture.
        //              quickMapper.beginGesture(
        //                          static_cast<QuickParameterMapper::Control>(control));
        //          },
        //
        //          // Gesture changes.
        //          [this](QuickViewComponent::Control control, float amount)
        //          {
        //              // Apply the gesture to the underlying parameters.
        //              // amount is in [-1, 1].
        //              quickMapper.updateGesture(
        //                          static_cast<QuickParameterMapper::Control>(control),
        //                          amount);
        //          },
        //
        //          // Gesture ends.
        //          [this](QuickViewComponent::Control control)
        //          {
        //              // Finish the gesture.
        //              // The resulting parameter values remain unchanged.
        //              quickMapper.endGesture(
        //                          static_cast<QuickParameterMapper::Control>(control));
        //          }
        //      );
        
        quickView.setFilterButtonCallback(
                                          [this](
                                                 std::size_t eqIndex,
                                                 bool isHigh,
                                                 bool shouldPass)
                                          {
                                              quickMapper.setFilterPass(
                                                                        eqIndex,
                                                                        isHigh,
                                                                        shouldPass);
                                          });
        
        lastTimerTimeMs =
        juce::Time::getMillisecondCounterHiRes();
        
        startTimerHz(20);
    }
    
    ~LowerPanelComponent() override
    {
        stopTimer();
    }
    
    //==========================================================================
    void resized() override
    {
        auto area =
        getLocalBounds().reduced(2);
        
        // Every component occupies the same lower-panel area.
        //
        // We don't need to know anything about the internal geometry
        // of ParaNormalComponent or HypeClipperComponent here.
        
        for (auto& eq : eqs)
            eq.setBounds(area);
        
        for (auto& clipper : hypeClippers)
            clipper.setBounds(area);
        
        quickView.setBounds(area);
    }
    
    //==========================================================================
    void paint(juce::Graphics& g) override
    {
        auto bounds =
        getLocalBounds().reduced(2);
        
        g.setColour(
                    VisualStyle::panelBackground);
        
        g.fillRoundedRectangle(
                               bounds.toFloat(),
                               VisualStyle::Geometry::componentCornerRadius);
        
        g.setColour(
                    VisualStyle::Palette::orange.dim);
        
        g.drawRoundedRectangle(
                               bounds.toFloat(),
                               VisualStyle::Geometry::componentCornerRadius,
                               VisualStyle::Geometry::componentBorderThickness);
    }
    
    //==========================================================================
    void showComponent(int index)
    {
        hideAll();
        
        switch (index)
        {
            case 0:
                eqs[0].setVisible(true);
                eqs[0].toFront(false);
                break;
                
            case 1:
                hypeClippers[0].setVisible(true);
                hypeClippers[0].toFront(false);
                break;
                
            case 2:
                eqs[1].setVisible(true);
                eqs[1].toFront(false);
                break;
                
            case 3:
                hypeClippers[1].setVisible(true);
                hypeClippers[1].toFront(false);
                break;
                
            case 4:
                eqs[2].setVisible(true);
                eqs[2].toFront(false);
                break;
                
            case 5:
                quickView.setVisible(true);
                quickView.toFront(false);
                
                // Don't wait for the next timer tick.
                refreshQuickView();
                
                break;
                
            default:
                break;
        }
    }
    
    void refreshQuickView()
    {
        // Update the nine visualization meters.
        for (std::size_t i = 0;
             i < static_cast<std::size_t>(
                                          QuickViewComponent::numControls);
             ++i)
        {
            const auto quickControl =
            static_cast<QuickViewComponent::Control>(i);
            
            const auto mapperControl =
            static_cast<QuickParameterMapper::Control>(i);
            
            const float value =
            quickMapper.getVisualizationValue(mapperControl);
            
            quickView.setVisualizationValue(
                                            quickControl,
                                            value);
        }
        
        // Update the six filter buttons.
        for (std::size_t eq = 0; eq < 3; ++eq)
        {
            quickView.setFilterButtonState(
                                           eq,
                                           false,
                                           quickMapper.isFilterPass(eq, false));
            
            quickView.setFilterButtonState(
                                           eq,
                                           true,
                                           quickMapper.isFilterPass(eq, true));
        }
    }
    
    void timerCallback() override
    {
        const double nowMs =
        juce::Time::getMillisecondCounterHiRes();
        
        double deltaTime =
        (nowMs - lastTimerTimeMs) / 1000.0;
        
        lastTimerTimeMs = nowMs;
        
        // Avoid unusually large jumps after a delayed timer callback.
        deltaTime = juce::jlimit(
                                 0.0,
                                 0.1,
                                 deltaTime);
        
        //==============================================================
        // Continuous TouchBand processing
        //==============================================================
        
        constexpr float maximumSpeed = 2.5f;
        
        for (std::size_t i = 0;
             i < quickGestureActive.size();
             ++i)
        {
            if (!quickGestureActive[i])
                continue;
            
            const float gesture =
            quickGestureValues[i];
            
            if (std::abs(gesture) < 0.0001f)
                continue;
            
            // TouchBand already applies a quadratic response.
            // Therefore, we use its value directly here.
            const float speed =
            maximumSpeed * std::abs(gesture);
            
            // Convert speed into an increment for this timer tick.
            const float increment =
            std::copysign(
                          speed * static_cast<float>(deltaTime),
                          gesture);
            
            quickMapper.updateGestureIncremental(
                                                 static_cast<QuickParameterMapper::Control>(i),
                                                 increment);
        }
        
        //==============================================================
        // Visualization and filter-button updates
        //==============================================================
        
        if (quickView.isVisible())
            refreshQuickView();
    }
    
    //    void timerCallback() override
    //    {
    //        // There is no reason to poll the Quick View when
    //        // another component is being displayed.
    //        if (!quickView.isVisible())
    //            return;
    //
    //        refreshQuickView();
    //    }
    
    private:
    
    //==========================================================================
    void hideAll()
    {
        for (auto& eq : eqs)
            eq.setVisible(false);
        
        for (auto& clipper : hypeClippers)
            clipper.setVisible(false);
        
        quickView.setVisible(false);
    }
    
    //==========================================================================
    JuggernautAudioProcessorEditor& processor;
    
    static constexpr std::size_t numEQs = 3;
    static constexpr std::size_t numHypeClippers = 2;
    
    std::array<ParaNormalComponent, numEQs> eqs;
    std::array<HypeClipperComponent, numHypeClippers> hypeClippers;
    QuickViewComponent quickView;
    QuickParameterMapper quickMapper;
    
    std::array<float, QuickViewComponent::numControls>
    quickGestureValues {};
    
    std::array<bool, QuickViewComponent::numControls>
    quickGestureActive {};
    
    double lastTimerTimeMs = 0.0;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
                                                 LowerPanelComponent)
};


//==============================================================================
// Editor
//==============================================================================

JuggernautAudioProcessorEditor::
JuggernautAudioProcessorEditor(
                               JuggernautAudioProcessor& p)
: AudioProcessorEditor(&p),
audioProcessor(p)
{
    //==========================================================================
    // AI UI button
    
    addAndMakeVisible(quickButton);
    
    configureNavigationButton(
                              quickButton,
                              "Quick");
    
    quickButton.onClick = [this]()
    {
        showComponent(5);
    };
    //==========================================================================
    // Chain buttons
    
    constexpr std::array<const char*, 5> names =
    {
        "EQ1",
        "HC1",
        "EQ2",
        "HC2",
        "EQ3"
    };
    
    for (std::size_t i = 0; i < chainButtons.size(); ++i)
    {
        addAndMakeVisible(chainButtons[i]);
        
        configureNavigationButton(
                                  chainButtons[i],
                                  names[i]);
        
        chainButtons[i].onClick =
        [this, i]()
        {
            showComponent(
                          static_cast<int>(i));
        };
    }
    
    //==========================================================================
    // IN / OUT labels
    
    addAndMakeVisible(inputLabel);
    addAndMakeVisible(outputLabel);
    
    inputLabel.setText(
                       "IN",
                       juce::dontSendNotification);
    
    outputLabel.setText(
                        "OUT",
                        juce::dontSendNotification);
    
    inputLabel.setJustificationType(
                                    juce::Justification::centred);
    
    outputLabel.setJustificationType(
                                     juce::Justification::centred);
    
    inputLabel.setColour(
                         juce::Label::textColourId,
                         VisualStyle::Palette::orange.highlight);
    
    outputLabel.setColour(
                          juce::Label::textColourId,
                          VisualStyle::Palette::orange.highlight);
    
    inputLabel.setFont(
                       VisualStyle::getDefaultFont(
                                                   VisualStyle::FontSize::normal));
    
    outputLabel.setFont(
                        VisualStyle::getDefaultFont(
                                                    VisualStyle::FontSize::normal));
    
    //==========================================================================
    // Lower panel
    
    lowerPanel =
    std::make_unique<LowerPanelComponent>(*this);
    
    addAndMakeVisible(*lowerPanel);
    
    //==========================================================================
    // Initial size
    
    setSize(800, 600);
    
    // Start with the first EQ visible.
    showComponent(5);
}


//==============================================================================

JuggernautAudioProcessorEditor::
~JuggernautAudioProcessorEditor()
{
}


//==============================================================================
// Navigation appearance
//==============================================================================

void JuggernautAudioProcessorEditor::
configureNavigationButton(
                          juce::TextButton& button,
                          const juce::String& text)
{
    button.setButtonText(text);
    
    button.setColour(
                     juce::TextButton::buttonColourId,
                     VisualStyle::panelBackground);
    
    button.setColour(
                     juce::TextButton::buttonOnColourId,
                     VisualStyle::Palette::orange.highlight);
    
    button.setColour(
                     juce::TextButton::textColourOffId,
                     VisualStyle::Palette::orange.highlight);
    
    button.setColour(
                     juce::TextButton::textColourOnId,
                     VisualStyle::background);
    
    button.setColour(
                     juce::ComboBox::outlineColourId,
                     VisualStyle::Palette::orange.dim);
    
    button.setClickingTogglesState(true);
}


//==============================================================================
// Component selection
//==============================================================================

void JuggernautAudioProcessorEditor::
showComponent(int index)
{
    lowerPanel->showComponent(index);
    
    quickButton.setToggleState(
                               index == 5,
                               juce::dontSendNotification);
    
    for (std::size_t i = 0;
         i < chainButtons.size();
         ++i)
    {
        chainButtons[i].setToggleState(
                                       static_cast<int>(i) == index,
                                       juce::dontSendNotification);
    }
}


//==============================================================================
// Painting
//==============================================================================

void JuggernautAudioProcessorEditor::
paint(juce::Graphics& g)
{
    g.fillAll(
              VisualStyle::background);
}


//==============================================================================
// Layout
//==============================================================================

void JuggernautAudioProcessorEditor::
resized()
{
    auto area =
    getLocalBounds();
    
    //==========================================================================
    // Main vertical division
    //
    // Upper navigation = 1/3
    // Lower component  = 2/3
    
    const int upperHeight =
    area.getHeight() / 3;
    
    auto upperArea =
    area.removeFromTop(upperHeight);
    
    auto lowerArea =
    area;
    
    //==========================================================================
    // Upper area: two levels
    //
    // Level 1 = AI UI
    // Level 2 = signal chain
    
    const int navigationUnit =
    upperArea.getHeight() / 5;
    
    auto aiArea =
    upperArea.removeFromTop(
                            2 * navigationUnit);
    
    auto chainArea =
    upperArea;
    
    //==========================================================================
    // AI UI button
    //
    // Deliberately derived from the available area rather than using
    // a fixed button width/height.
    
    const int aiButtonWidth =
    aiArea.getWidth() / 4;
    
    const int aiButtonHeight =
    aiArea.getHeight() / 2;
    
    quickButton.setBounds(
                          aiArea.getCentreX() - aiButtonWidth / 2,
                          aiArea.getCentreY() - aiButtonHeight / 2,
                          aiButtonWidth,
                          aiButtonHeight);
    
    //==========================================================================
    // Signal chain
    //
    // IN | EQ1 | HC1 | EQ2 | HC2 | EQ3 | OUT
    //
    // We use narrower end-labels and equal-width processing buttons.
    //
    // Relative widths:
    //
    //     IN     = 1
    //     EQ1    = 2
    //     HC1    = 2
    //     EQ2    = 2
    //     HC2    = 2
    //     EQ3    = 2
    //     OUT    = 1
    //
    // Plus six equal gaps.
    //
    // Total = 18 units.
    
    const int chainUnit =
    static_cast<int>(
                     chainArea.getWidth() / 18.0f);
    
    auto inArea =
    chainArea.removeFromLeft(
                             chainUnit);
    
    chainArea.removeFromLeft(chainUnit);
    
    auto eq1Area =
    chainArea.removeFromLeft(
                             2 * chainUnit);
    
    chainArea.removeFromLeft(chainUnit);
    
    auto hc1Area =
    chainArea.removeFromLeft(
                             2 * chainUnit);
    
    chainArea.removeFromLeft(chainUnit);
    
    auto eq2Area =
    chainArea.removeFromLeft(
                             2 * chainUnit);
    
    chainArea.removeFromLeft(chainUnit);
    
    auto hc2Area =
    chainArea.removeFromLeft(
                             2 * chainUnit);
    
    chainArea.removeFromLeft(chainUnit);
    
    auto eq3Area =
    chainArea.removeFromLeft(
                             2 * chainUnit);
    
    chainArea.removeFromLeft(chainUnit);
    
    auto outArea =
    chainArea.removeFromLeft(
                             chainUnit);
    
    //==========================================================================
    // Give the controls a little vertical breathing room.
    //
    // This is analogous to the reduced() operations in HypeClipper rather
    // than hard-coding their actual dimensions.
    
    auto buttonBounds =
    [](juce::Rectangle<int> r)
    {
        return r.reduced(
                         r.getWidth() / 10,
                         r.getHeight() / 5);
    };
    
    inputLabel.setBounds(
                         buttonBounds(inArea));
    
    chainButtons[0].setBounds(
                              buttonBounds(eq1Area));
    
    chainButtons[1].setBounds(
                              buttonBounds(hc1Area));
    
    chainButtons[2].setBounds(
                              buttonBounds(eq2Area));
    
    chainButtons[3].setBounds(
                              buttonBounds(hc2Area));
    
    chainButtons[4].setBounds(
                              buttonBounds(eq3Area));
    
    outputLabel.setBounds(
                          buttonBounds(outArea));
    
    //==========================================================================
    // Lower panel
    
    lowerPanel->setBounds(
                          lowerArea.reduced(2));
}

}
