/*
  ==============================================================================

    QuickViewComponent.cpp
    Created: 4 Nov 2026 10:36:06am
    Author:  Maximos Kaliakatsos-Papakostas

  ==============================================================================
*/

#include "QuickViewComponent.h"

namespace Juggernaut{

//==============================================================================
QuickViewComponent::QuickViewComponent()
{
    //==========================================================================
    // Block labels
    
    for (std::size_t i = 0; i < blockLabels.size(); ++i)
    {
        addAndMakeVisible(blockLabels[i]);
        
        configureLabel(
                       blockLabels[i],
                       blockNames[i],
                       true);
    }
    
    //==========================================================================
    // Touch bands and their labels
    
    for (std::size_t i = 0; i < numControls; ++i)
    {
        addAndMakeVisible(touchBands[i]);
        addAndMakeVisible(labels[i]);
        addAndMakeVisible(meters[i]);
        
        configureLabel(
                       labels[i],
                       controlNames[i],
                       false);
        
        touchBands[i].setActive(true);
        
        touchBands[i].onGestureStart =
        [this, i]()
        {
            meters[i].setHighlighted(true);
            
            if (gestureStartCallback)
                gestureStartCallback(controls[i]);
        };
        
        touchBands[i].onValueChanged =
        [this, i](float value)
        {
            if (gestureChangeCallback)
                gestureChangeCallback(
                                      controls[i],
                                      value);
        };
        
        touchBands[i].onGestureEnd =
        [this, i]()
        {
            meters[i].setHighlighted(false);
            
            if (gestureEndCallback)
                gestureEndCallback(controls[i]);
        };
    }
    
    struct FilterButtonInfo
    {
        std::size_t eqIndex;
        bool isHigh;
    };
    
    // Order: EQ1 Left, EQ2 Left, EQ1 Right, EQ2 Right,
    //        EQ3 Left, EQ3 Right.
    static constexpr std::array<FilterButtonInfo, 6> filterInfo
    {{
        { 0, false },
        { 1, false },
        { 0, true  },
        { 1, true  },
        { 2, false },
        { 2, true  }
    }};
    
    for (std::size_t i = 0; i < filterButtons.size(); ++i)
    {
        auto& button = filterButtons[i];
        
        addAndMakeVisible(button);
        
        button.setClickingTogglesState(false);
        
        button.setColour(
                         juce::TextButton::buttonColourId,
                         VisualStyle::panelBackground);
        
        button.setColour(
                         juce::TextButton::textColourOffId,
                         VisualStyle::Palette::orange.highlight);
        
        button.setColour(
                         juce::TextButton::textColourOnId,
                         VisualStyle::Palette::orange.highlight);
        
        button.setColour(
                         juce::ComboBox::outlineColourId,
                         VisualStyle::Palette::orange.dim);
        
        button.setButtonText("-");
        
        button.onClick = [this, i]()
        {
            const auto info = filterInfo[i];
            
            const bool newPassState =
            !filterPassStates[i];
            
            if (filterButtonCallback)
            {
                filterButtonCallback(
                                     info.eqIndex,
                                     info.isHigh,
                                     newPassState);
            }
        };
    }
}

//==============================================================================
void QuickViewComponent::setGestureCallbacks(
                                             GestureStartCallback onStart,
                                             GestureChangeCallback onChange,
                                             GestureEndCallback onEnd)
{
    gestureStartCallback = std::move(onStart);
    gestureChangeCallback = std::move(onChange);
    gestureEndCallback = std::move(onEnd);
}

//==============================================================================
void QuickViewComponent::configureLabel(
                                        juce::Label& label,
                                        const juce::String& text,
                                        bool isBlockLabel)
{
    label.setText(
                  text,
                  juce::dontSendNotification);
    
    label.setJustificationType(
                               juce::Justification::centred);
    
    label.setColour(
                    juce::Label::textColourId,
                    isBlockLabel
                    ? VisualStyle::Palette::orange.highlight
                    : VisualStyle::Palette::orange.highlight);
    
    label.setFont(
                  VisualStyle::getDefaultFont(
                                              isBlockLabel
                                              ? VisualStyle::FontSize::normal
                                              : VisualStyle::FontSize::small));
    
    label.setInterceptsMouseClicks(false, false);
}

//==============================================================================
void QuickViewComponent::paint(juce::Graphics& g)
{
    auto bounds =
    getLocalBounds().reduced(2).toFloat();
    
    g.setColour(
                VisualStyle::panelBackground);
    
    g.fillRoundedRectangle(
                           bounds,
                           VisualStyle::Geometry::componentCornerRadius);
    
    g.setColour(
                VisualStyle::Palette::orange.dim);
    
    g.drawRoundedRectangle(
                           bounds,
                           VisualStyle::Geometry::componentCornerRadius,
                           VisualStyle::Geometry::componentBorderThickness);
    
    // Subtle vertical separation between the three blocks.
    
    const float blockWidth =
    bounds.getWidth() / 3.0f;
    
    g.setColour(
                VisualStyle::Palette::orange.dim.withAlpha(0.3f));
    
    for (int i = 1; i < 3; ++i)
    {
        const float x =
        bounds.getX() + i * blockWidth;
        
        g.drawVerticalLine(
                           static_cast<int>(x),
                           bounds.getY() + 10.0f,
                           bounds.getBottom() - 10.0f);
    }
}

////==============================================================================
void QuickViewComponent::resized()
{
    auto area = getLocalBounds().reduced(12);
    
    //==============================================================
    // Horizontal geometry
    //==============================================================
    
    constexpr int blockGap = 16;
    constexpr int blockSidePadding = 6;
    constexpr int columnGap = 10;
    constexpr int bandInset = 5;
    
    const int totalBlockGaps = 2 * blockGap;
    
    const int totalBlockWidth =
    juce::jmax(0, area.getWidth() - totalBlockGaps);
    
    //==============================================================
    // Vertical geometry
    //==============================================================
    
    const int headerHeight =
    juce::jmax(28, area.getHeight() / 9);
    
    const int headerGap = 8;
    
    const int labelHeight =
    juce::jmax(24, area.getHeight() / 12);
    
    const int labelGap = 5;
    
    //==============================================================
    // Filter-button geometry
    //==============================================================
    
    constexpr int filterButtonHeight = 22;
    constexpr int filterButtonGap = 3;
    constexpr int filterButtonBottomGap = 5;
    
    constexpr int meterWidth = 6;
    constexpr int meterGap = 4;
    
    // Reset button bounds before laying them out.
    for (auto& button : filterButtons)
        button.setBounds(0, 0, 0, 0);
    
    //==============================================================
    // Three blocks
    //==============================================================
    
    for (int block = 0; block < 3; ++block)
    {
        // Calculate both edges independently.
        // This distributes rounding differences evenly.
        
        const int blockLeft =
        area.getX()
        + (totalBlockWidth * block) / 3
        + block * blockGap;
        
        const int blockRight =
        area.getX()
        + (totalBlockWidth * (block + 1)) / 3
        + block * blockGap;
        
        auto blockArea = juce::Rectangle<int>(
                                              blockLeft,
                                              area.getY(),
                                              blockRight - blockLeft,
                                              area.getHeight());
        
        blockArea = blockArea.reduced(
                                      blockSidePadding, 0);
        
        //==========================================================
        // Block heading
        //==========================================================
        
        blockLabels[block].setBounds(
                                     blockArea.removeFromTop(headerHeight));
        
        blockArea.removeFromTop(headerGap);
        
        //==========================================================
        // Separate label and TouchBand areas
        //==========================================================
        
        auto labelsArea =
        blockArea.removeFromBottom(labelHeight);
        
        blockArea.removeFromBottom(labelGap);
        
        auto bandsArea = blockArea;
        
        //==========================================================
        // Three equal-width columns
        //==========================================================
        
        const int totalColumnWidth =
        juce::jmax(
                   0,
                   bandsArea.getWidth() - 2 * columnGap);
        
        for (int column = 0; column < 3; ++column)
        {
            const int columnLeft =
            bandsArea.getX()
            + (totalColumnWidth * column) / 3
            + column * columnGap;
            
            const int columnRight =
            bandsArea.getX()
            + (totalColumnWidth * (column + 1)) / 3
            + column * columnGap;
            
            auto columnArea = juce::Rectangle<int>(
                                                   columnLeft,
                                                   bandsArea.getY(),
                                                   columnRight - columnLeft,
                                                   bandsArea.getHeight());
            
            const std::size_t index =
            static_cast<std::size_t>(
                                     block * 3 + column);
            
            //======================================================
            // Labels
            //======================================================
            
            auto labelArea = columnArea.withY(
                                              labelsArea.getY()).withHeight(
                                                                            labelsArea.getHeight());
            
            labels[index].setBounds(
                                    labelArea.reduced(1, 0));
            
            //======================================================
            // Filter buttons
            //======================================================
            
            // Reserve the same height in every column.
            // This keeps all TouchBands aligned vertically.
            
            auto buttonArea =
            columnArea.removeFromTop(filterButtonHeight);
            
            columnArea.removeFromTop(filterButtonBottomGap);
            
            // PRE LOW: EQ1 + EQ2
            if (block == 0 && column == 0)
            {
                const int buttonWidth =
                (buttonArea.getWidth() - filterButtonGap) / 2;
                
                filterButtons[0].setBounds(
                                           buttonArea.removeFromLeft(buttonWidth));
                
                buttonArea.removeFromLeft(filterButtonGap);
                
                filterButtons[1].setBounds(buttonArea);
            }
            
            // PRE HIGH: EQ1 + EQ2
            else if (block == 0 && column == 2)
            {
                const int buttonWidth =
                (buttonArea.getWidth() - filterButtonGap) / 2;
                
                filterButtons[2].setBounds(
                                           buttonArea.removeFromLeft(buttonWidth));
                
                buttonArea.removeFromLeft(filterButtonGap);
                
                filterButtons[3].setBounds(buttonArea);
            }
            
            // POST LOW: EQ3
            else if (block == 2 && column == 0)
            {
                filterButtons[4].setBounds(buttonArea);
            }
            
            // POST HIGH: EQ3
            else if (block == 2 && column == 2)
            {
                filterButtons[5].setBounds(buttonArea);
            }
            
            //======================================================
            // TouchBand and visualization meter
            //======================================================
            
            auto bandArea = columnArea.reduced(
                                               bandInset, 0);
            
            // Reserve a narrow strip on the right for the meter.
            auto meterArea =
            bandArea.removeFromRight(meterWidth);
            
            bandArea.removeFromRight(meterGap);
            
            touchBands[index].setBounds(bandArea);
            
            meters[index].setBounds(meterArea);
        }
    }
}


//void QuickViewComponent::resized()
//{
//    auto area = getLocalBounds().reduced(12);
//
//    //==============================================================
//    // Horizontal geometry
//    //==============================================================
//
//    constexpr int blockGap = 16;
//    constexpr int blockSidePadding = 6;
//    constexpr int columnGap = 10;
//    constexpr int bandInset = 5;
//
//    const int totalBlockGaps = 2 * blockGap;
//
//    const int totalBlockWidth =
//        juce::jmax(0, area.getWidth() - totalBlockGaps);
//
//    //==============================================================
//    // Vertical geometry
//    //==============================================================
//
//    const int headerHeight =
//        juce::jmax(28, area.getHeight() / 9);
//
//    const int headerGap = 8;
//
//    const int labelHeight =
//        juce::jmax(24, area.getHeight() / 12);
//
//    const int labelGap = 5;
//
//    //==============================================================
//    // Three blocks
//    //==============================================================
//
//    for (int block = 0; block < 3; ++block)
//    {
//        // Calculate both edges independently.
//        // This distributes rounding differences evenly.
//
//        const int blockLeft =
//            area.getX()
//            + (totalBlockWidth * block) / 3
//            + block * blockGap;
//
//        const int blockRight =
//            area.getX()
//            + (totalBlockWidth * (block + 1)) / 3
//            + block * blockGap;
//
//        auto blockArea = juce::Rectangle<int>(
//            blockLeft,
//            area.getY(),
//            blockRight - blockLeft,
//            area.getHeight());
//
//        blockArea = blockArea.reduced(
//            blockSidePadding, 0);
//
//        //==========================================================
//        // Block heading
//        //==========================================================
//
//        blockLabels[block].setBounds(
//            blockArea.removeFromTop(headerHeight));
//
//        blockArea.removeFromTop(headerGap);
//
//        //==========================================================
//        // Separate label and TouchBand areas
//        //==========================================================
//
//        auto labelsArea =
//            blockArea.removeFromBottom(labelHeight);
//
//        blockArea.removeFromBottom(labelGap);
//
//        auto bandsArea = blockArea;
//
//        //==========================================================
//        // Three equal-width columns
//        //==========================================================
//
//        const int totalColumnWidth =
//            juce::jmax(
//                0,
//                bandsArea.getWidth() - 2 * columnGap);
//
//        for (int column = 0; column < 3; ++column)
//        {
//            const int columnLeft =
//                bandsArea.getX()
//                + (totalColumnWidth * column) / 3
//                + column * columnGap;
//
//            const int columnRight =
//                bandsArea.getX()
//                + (totalColumnWidth * (column + 1)) / 3
//                + column * columnGap;
//
//            auto columnArea = juce::Rectangle<int>(
//                columnLeft,
//                bandsArea.getY(),
//                columnRight - columnLeft,
//                bandsArea.getHeight());
//
//            const std::size_t index =
//                static_cast<std::size_t>(
//                    block * 3 + column);
//
//            // Labels use the FULL column width.
//
//            auto labelArea = columnArea.withY(
//                labelsArea.getY()).withHeight(
//                    labelsArea.getHeight());
//
//            labels[index].setBounds(
//                labelArea.reduced(1, 0));
//
//            // TouchBands are narrower and centered.
//
//            auto bandArea = columnArea.reduced(
//                bandInset, 0);
//
//            touchBands[index].setBounds(
//                bandArea);
//        }
//    }
//}

void QuickViewComponent::setFilterButtonCallback(
                                                 FilterButtonCallback callback)
{
    filterButtonCallback = std::move(callback);
}

void QuickViewComponent::setFilterButtonState(
                                              std::size_t eqIndex,
                                              bool isHigh,
                                              bool isPass)
{
    // Same ordering as filterInfo above.
    std::size_t buttonIndex = 0;
    
    if (eqIndex == 0)
        buttonIndex = isHigh ? 2 : 0;
    else if (eqIndex == 1)
        buttonIndex = isHigh ? 3 : 1;
    else if (eqIndex == 2)
        buttonIndex = isHigh ? 5 : 4;
    else
        return;
    
    filterPassStates[buttonIndex] = isPass;
    
    filterButtons[buttonIndex].setButtonText(
                                             isPass ? "|" : "-");
    
    filterButtons[buttonIndex].repaint();
}

void QuickViewComponent::setVisualizationValue(
                                               Control control,
                                               float value)
{
    const auto index = static_cast<std::size_t>(control);
    
    if (index >= numControls)
        return;
    
    meters[index].setValue(value);
}

void QuickViewComponent::setControlHighlighted(
                                               Control control,
                                               bool highlighted)
{
    const auto index = static_cast<std::size_t>(control);
    
    if (index >= numControls)
        return;
    
    meters[index].setHighlighted(highlighted);
}

}
