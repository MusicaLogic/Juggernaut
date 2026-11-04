/*
  ==============================================================================

    QuickViewComponent.cpp
    Created: 4 Nov 2026 10:36:06am
    Author:  Maximos Kaliakatsos-Papakostas

  ==============================================================================
*/

#include "QuickViewComponent.h"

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

        configureLabel(
            labels[i],
            controlNames[i],
            false);

        touchBands[i].setActive(true);

        touchBands[i].onGestureStart =
            [this, i]()
            {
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
                if (gestureEndCallback)
                    gestureEndCallback(controls[i]);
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

//==============================================================================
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

            // Labels use the FULL column width.

            auto labelArea = columnArea.withY(
                labelsArea.getY()).withHeight(
                    labelsArea.getHeight());

            labels[index].setBounds(
                labelArea.reduced(1, 0));

            // TouchBands are narrower and centered.

            auto bandArea = columnArea.reduced(
                bandInset, 0);

            touchBands[index].setBounds(
                bandArea);
        }
    }
}



//void QuickViewComponent::resized()
//{
//    auto area =
//        getLocalBounds().reduced(12);
//
//    const int blockWidth =
//        area.getWidth() / 3;
//
//    const int headerHeight =
//        juce::jmax(28, area.getHeight() / 9);
//
//    const int labelHeight =
//        juce::jmax(20, area.getHeight() / 12);
//
//    for (int block = 0; block < 3; ++block)
//    {
//        auto blockArea =
//            area.removeFromLeft(blockWidth);
//
//        // Small horizontal spacing between blocks.
//        blockArea = blockArea.reduced(8, 0);
//
//        blockLabels[block].setBounds(
//            blockArea.removeFromTop(headerHeight));
//
//        blockArea.removeFromTop(8);
//
//        // Three equal-width vertical touch bands.
//        const int columnWidth =
//            blockArea.getWidth() / 7;
//
//        for (int column = 0; column < 3; ++column)
//        {
//            const std::size_t index =
//                static_cast<std::size_t>(
//                    block * 3 + column);
//            // first put a gap
//            blockArea.removeFromLeft(columnWidth);
//            auto columnArea =
//                blockArea.removeFromLeft(columnWidth);
//
//            columnArea = columnArea.reduced(5, 0);
//            
//            labels[index].setBounds(
//                columnArea.removeFromBottom(labelHeight));
//            
//            columnArea.removeFromBottom(5);
//
//            touchBands[index].setBounds(
//                columnArea);
//        }
//        // also put a gap at the end
//        blockArea.removeFromRight(columnWidth);
//        
//        // Leave the remainder for the next block.
//        if (block < 2)
//            area.removeFromLeft(8);
//    }
//}
