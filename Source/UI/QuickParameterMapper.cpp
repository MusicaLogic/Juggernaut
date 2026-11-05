/*
  ==============================================================================

    QuickParameterMapper.cpp
    Created: 5 Nov 2026 6:27:24am
    Author:  Maximos Kaliakatsos-Papakostas

  ==============================================================================
*/

#include "QuickParameterMapper.h"

#include <cmath>

// ================================================================
// Constants
// ================================================================

namespace
{
    constexpr float minimumGainDb = -12.0f;
    constexpr float maximumGainDb = 6.0f;
    constexpr float shelfGainThreshold = -6.0f;

    constexpr float minimumPreGainDb = 0.0f;
    constexpr float maximumPreGainDb = 48.0f;

    constexpr float minimumPostGainDb = -16.0f;
    constexpr float maximumPostGainDb = 0.0f;

    constexpr float minimumLowFrequency = 20.0f;
    constexpr float maximumLowFrequency = 250.0f;

    constexpr float minimumMidFrequency = 250.0f;
    constexpr float maximumMidFrequency = 3000.0f;
    constexpr float midInertiaFrequency = 1000.0f;

    constexpr float minimumHighFrequency = 3000.0f;
    constexpr float maximumHighFrequency = 20000.0f;

    // Relative locked post-gain relationship:
    //
    // Post = -16 * (Pre / 48)
    //
    // Therefore:
    //
    // Change in Post = -16 * (Change in Pre / 48)

    constexpr float postGainRatio = -16.0f / 48.0f;

    const QuickGestureMath::Response gainResponse
    {
        0.32f,
        0.32f
    };

    const QuickGestureMath::Response frequencyResponse
    {
        0.16f,
        0.16f
    };

    // How quickly the middle frequency approaches 1 kHz.
    constexpr QuickGestureMath::Response midFrequencyResponse
    {
        0.65f, 0.65f
    };

    // How quickly the Q is reduced.
    constexpr QuickGestureMath::Response midQResponse
    {
        0.90f, 0.90f
    };

    float getGestureFraction(
        float amount,
        QuickGestureMath::Response response)
    {
        return QuickGestureMath::apply(
            0.0f,
            std::abs(amount),
            0.0f,
            1.0f,
            response);
    }
}

// ================================================================
// Construction
// ================================================================

QuickParameterMapper::QuickParameterMapper(
    juce::AudioProcessorValueTreeState& parameterState)
    : apvts(parameterState)
{
}

// ================================================================
// Parameter IDs
// ================================================================

juce::String QuickParameterMapper::eqID(
    std::size_t eqIndex,
    const juce::String& suffix)
{
    return "eq"
        + juce::String(static_cast<int>(eqIndex + 1))
        + suffix;
}

juce::String QuickParameterMapper::clipID(
    std::size_t clipIndex,
    const juce::String& suffix)
{
    return "clip"
        + juce::String(static_cast<int>(clipIndex + 1))
        + suffix;
}

// ================================================================
// General helpers
// ================================================================

std::size_t QuickParameterMapper::getControlIndex(
    Control control)
{
    return static_cast<std::size_t>(control);
}

float QuickParameterMapper::normalizedLimit(
    Parameter& parameter,
    float actualValue)
{
    return parameter.convertTo0to1(actualValue);
}

// Apply a gesture towards a boundary without snapping a parameter
// that may initially be outside the Quick control's preferred range.
//
// This is important because the Detailed view can leave a frequency
// outside the range used by its corresponding Quick control.

float QuickParameterMapper::applyToward(
    float startNormalized,
    float gesture,
    float minimumNormalized,
    float maximumNormalized,
    QuickGestureMath::Response response)
{
    gesture = juce::jlimit(-1.0f, 1.0f, gesture);

    if (std::abs(gesture) < 0.0001f)
        return startNormalized;

    if (gesture > 0.0f)
    {
        // Already at or beyond the upper limit.
        if (startNormalized >= maximumNormalized)
            return startNormalized;

        // Use the starting value as the temporary lower boundary.
        return QuickGestureMath::apply(
            startNormalized,
            gesture,
            startNormalized,
            maximumNormalized,
            response);
    }

    // Already at or beyond the lower limit.
    if (startNormalized <= minimumNormalized)
        return startNormalized;

    // Use the starting value as the temporary upper boundary.
    return QuickGestureMath::apply(
        startNormalized,
        gesture,
        minimumNormalized,
        startNormalized,
        response);
}

void QuickParameterMapper::setActualValue(
    Parameter& parameter,
    float actualValue)
{
    const float normalized =
        parameter.convertTo0to1(actualValue);

    // Avoid unnecessary host notifications.
    if (std::abs(parameter.getValue() - normalized) > 0.000001f)
    {
        parameter.setValueNotifyingHost(normalized);
    }
}

// ================================================================
// Snapshot handling
// ================================================================

void QuickParameterMapper::addSnapshot(
    GestureState& state,
    const juce::String& parameterID)
{
    // Avoid duplicate snapshots.
    if (findSnapshot(state, parameterID) != nullptr)
        return;

    auto* parameter =
        dynamic_cast<Parameter*>(apvts.getParameter(parameterID));

    auto* rawValue =
        apvts.getRawParameterValue(parameterID);

    jassert(parameter != nullptr);
    jassert(rawValue != nullptr);

    if (parameter == nullptr || rawValue == nullptr)
        return;

    const float actualValue = rawValue->load();

    ParameterSnapshot snapshot;

    snapshot.id = parameterID;
    snapshot.parameter = parameter;
    snapshot.startValue = actualValue;
    snapshot.startNormalized =
        parameter->convertTo0to1(actualValue);

    state.parameters.push_back(snapshot);
}

void QuickParameterMapper::addEQSnapshots(
    GestureState& state,
    std::size_t eqIndex,
    const juce::String& bandName,
    bool includeType)
{
    addSnapshot(
        state,
        eqID(eqIndex, bandName + "Frequency"));

    addSnapshot(
        state,
        eqID(eqIndex, bandName + "Gain"));

    if (includeType)
    {
        addSnapshot(
            state,
            eqID(eqIndex, bandName + "Type"));
    }else{
        addSnapshot(
            state,
            eqID(eqIndex, bandName + "Q"));
    }
}

QuickParameterMapper::ParameterSnapshot*
QuickParameterMapper::findSnapshot(
    GestureState& state,
    const juce::String& parameterID)
{
    for (auto& snapshot : state.parameters)
    {
        if (snapshot.id == parameterID)
            return &snapshot;
    }

    return nullptr;
}

const QuickParameterMapper::ParameterSnapshot*
QuickParameterMapper::findSnapshot(
    const GestureState& state,
    const juce::String& parameterID) const
{
    for (const auto& snapshot : state.parameters)
    {
        if (snapshot.id == parameterID)
            return &snapshot;
    }

    return nullptr;
}

// ================================================================
// Configure each gesture
// ================================================================

void QuickParameterMapper::configureGesture(
    Control control,
    GestureState& state)
{
    switch (control)
    {
        // --------------------------------------------------------
        // PRE: EQ1 + EQ2
        // --------------------------------------------------------

        case Control::preLow:
            addEQSnapshots(state, 0, "Left", true);
            addEQSnapshots(state, 1, "Left", true);
            break;

        case Control::preMid:
            addEQSnapshots(state, 0, "Middle", false);
            addEQSnapshots(state, 1, "Middle", false);
            break;

        case Control::preHigh:
            addEQSnapshots(state, 0, "Right", true);
            addEQSnapshots(state, 1, "Right", true);
            break;

        // --------------------------------------------------------
        // DRIVE
        // --------------------------------------------------------

        case Control::driveGain:
        {
            for (std::size_t clip = 0; clip < 2; ++clip)
            {
                const auto lockID = clipID(clip, "Lock");

                auto* rawLock =
                    apvts.getRawParameterValue(lockID);

                jassert(rawLock != nullptr);

                state.clipLocked[clip] =
                    rawLock != nullptr && rawLock->load() > 0.5f;

                addSnapshot(
                    state,
                    clipID(clip, "Pre"));

                // When locked, the processor calculates post gain.
                // When unlocked, Quick modifies it relatively.
                if (!state.clipLocked[clip])
                {
                    addSnapshot(
                        state,
                        clipID(clip, "Post"));
                }
            }

            break;
        }

        case Control::driveBias:
            addSnapshot(state, clipID(0, "Bias"));
            addSnapshot(state, clipID(1, "Bias"));
            break;

        case Control::driveTube:
            addSnapshot(state, clipID(0, "Tube"));
            addSnapshot(state, clipID(1, "Tube"));
            break;

        // --------------------------------------------------------
        // POST: EQ3
        // --------------------------------------------------------

        case Control::postLow:
            addEQSnapshots(state, 2, "Left", true);
            break;

        case Control::postMid:
            addEQSnapshots(state, 2, "Middle", false);
            break;

        case Control::postHigh:
            addEQSnapshots(state, 2, "Right", true);
            break;

        case Control::count:
            break;
    }
}

// ================================================================
// Gesture lifecycle
// ================================================================

void QuickParameterMapper::beginGesture(Control control)
{
    auto& state = gestures[getControlIndex(control)];

    // Safeguard against an unfinished previous gesture.
    if (state.active)
        endGesture(control);

    state.parameters.clear();

    configureGesture(control, state);

    for (auto& snapshot : state.parameters)
    {
        if (snapshot.parameter != nullptr)
            snapshot.parameter->beginChangeGesture();
    }

    state.active = true;
}

void QuickParameterMapper::updateGesture(
    Control control,
    float amount)
{
    auto& state = gestures[getControlIndex(control)];

    if (!state.active)
        return;

    amount = juce::jlimit(-1.0f, 1.0f, amount);

    switch (control)
    {
        case Control::preLow:
        case Control::preMid:
        case Control::preHigh:
        case Control::postLow:
        case Control::postMid:
        case Control::postHigh:
            updateEQControl(control, state, amount);
            break;

        case Control::driveGain:
            updateDriveGain(state, amount);
            break;

        case Control::driveBias:
            updateDriveParameter(state, "Bias", amount);
            break;

        case Control::driveTube:
            updateDriveParameter(state, "Tube", amount);
            break;

        case Control::count:
            break;
    }
}

void QuickParameterMapper::endGesture(Control control)
{
    auto& state = gestures[getControlIndex(control)];

    if (!state.active)
        return;

    for (auto& snapshot : state.parameters)
    {
        if (snapshot.parameter != nullptr)
            snapshot.parameter->endChangeGesture();
    }

    state.parameters.clear();
    state.active = false;
}

// ================================================================
// EQ mappings
// ================================================================

void QuickParameterMapper::updateEQControl(
    Control control,
    GestureState& state,
    float amount)
{
    juce::String bandName;

    float minimumFrequency = minimumLowFrequency;
    float maximumFrequency = maximumLowFrequency;

    bool frequencyIncreasesWhenMovingUp = false;
    bool isEdgeBand = false;

    std::array<std::size_t, 2> eqIndices {};
    std::size_t numEQs = 0;

    switch (control)
    {
        case Control::preLow:
            bandName = "Left";
            eqIndices = { 0, 1 };
            numEQs = 2;
            isEdgeBand = true;
            frequencyIncreasesWhenMovingUp = false;
            break;

        case Control::preMid:
            bandName = "Middle";
            eqIndices = { 0, 1 };
            numEQs = 2;
            minimumFrequency = minimumMidFrequency;
            maximumFrequency = maximumMidFrequency;
            frequencyIncreasesWhenMovingUp = false;
            break;

        case Control::preHigh:
            bandName = "Right";
            eqIndices = { 0, 1 };
            numEQs = 2;
            minimumFrequency = minimumHighFrequency;
            maximumFrequency = maximumHighFrequency;
            isEdgeBand = true;
            frequencyIncreasesWhenMovingUp = true;
            break;

        case Control::postLow:
            bandName = "Left";
            eqIndices = { 2, 2 };
            numEQs = 1;
            isEdgeBand = true;
            frequencyIncreasesWhenMovingUp = false;
            break;

        case Control::postMid:
            bandName = "Middle";
            eqIndices = { 2, 2 };
            numEQs = 1;
            minimumFrequency = minimumMidFrequency;
            maximumFrequency = maximumMidFrequency;
            frequencyIncreasesWhenMovingUp = false;
            break;

        case Control::postHigh:
            bandName = "Right";
            eqIndices = { 2, 2 };
            numEQs = 1;
            minimumFrequency = minimumHighFrequency;
            maximumFrequency = maximumHighFrequency;
            isEdgeBand = true;
            frequencyIncreasesWhenMovingUp = true;
            break;

        default:
            return;
    }

    for (std::size_t i = 0; i < numEQs; ++i)
    {
        const auto eqIndex = eqIndices[i];

        const auto frequencyID =
            eqID(eqIndex, bandName + "Frequency");

        const auto gainID =
            eqID(eqIndex, bandName + "Gain");

        auto* frequencySnapshot =
            findSnapshot(state, frequencyID);

        auto* gainSnapshot =
            findSnapshot(state, gainID);

        if (frequencySnapshot == nullptr
            || gainSnapshot == nullptr)
            continue;

        // --------------------------------------------------------
        // Frequency
        // --------------------------------------------------------

        auto& frequencyParameter =
            *frequencySnapshot->parameter;

        const float minimumFrequencyNormal =
            normalizedLimit(
                frequencyParameter,
                minimumFrequency);

        const float maximumFrequencyNormal =
            normalizedLimit(
                frequencyParameter,
                maximumFrequency);

        // Low: up = lower frequency.
        // High: up = higher frequency.
        // Mid: up or down = move toward center
        const bool isMid =
            control == Control::preMid ||
            control == Control::postMid;
        if (isMid)
        {
            const float fraction =
                getGestureFraction(amount, midFrequencyResponse);

            const float startHz = frequencySnapshot->startValue;

            // Interpolate in logarithmic frequency space.
            const float newHz =
                std::exp(
                    std::log(startHz) +
                    (std::log(midInertiaFrequency) - std::log(startHz))
                        * fraction);

            setActualValue(
                *frequencySnapshot->parameter,
                newHz);
        }
        else
        {
            // Keep your existing Low / High frequency behavior here.
            const float frequencyGesture =
            frequencyIncreasesWhenMovingUp
            ? amount
            : -amount;
            
            const float newFrequencyNormal =
            applyToward(
                        frequencySnapshot->startNormalized,
                        frequencyGesture,
                        minimumFrequencyNormal,
                        maximumFrequencyNormal,
                        frequencyResponse);
            
            const float newFrequency =
            frequencyParameter.convertFrom0to1(
                                               newFrequencyNormal);
            
            setActualValue(
                           frequencyParameter,
                           newFrequency);
        }
        
        if (isMid)
        {
            auto* qSnapshot = findSnapshot(
                state,
                eqID(eqIndex, "MiddleQ"));
            
            if (qSnapshot != nullptr)
            {
                const float fraction =
                    getGestureFraction(amount, midQResponse);

                const float startQ = qSnapshot->startValue;

                const float minimumQ =
                    qSnapshot->parameter
                        ->getNormalisableRange().start;

                // Move Q downward in logarithmic space.
                const float newQ =
                    std::exp(
                        std::log(startQ) +
                        (std::log(minimumQ) - std::log(startQ))
                            * fraction);
                
                setActualValue(
                    *qSnapshot->parameter,
                    newQ);
            }
        }

        // --------------------------------------------------------
        // Gain
        // --------------------------------------------------------

        auto& gainParameter =
            *gainSnapshot->parameter;

        const float minimumGainNormal =
            normalizedLimit(
                gainParameter,
                minimumGainDb);

        const float maximumGainNormal =
            normalizedLimit(
                gainParameter,
                maximumGainDb);

        // Up increases gain; down decreases gain.
        const float newGainNormal =
            QuickGestureMath::apply(
                gainSnapshot->startNormalized,
                amount,
                minimumGainNormal,
                maximumGainNormal,
                gainResponse);

        const float newGainDb =
            gainParameter.convertFrom0to1(
                newGainNormal);

        setActualValue(
            gainParameter,
            newGainDb);

        // --------------------------------------------------------
        // Shelf / pass conversion
        // --------------------------------------------------------

        if (isEdgeBand)
        {
            const auto typeID =
                eqID(eqIndex, bandName + "Type");

            auto* typeSnapshot =
                findSnapshot(state, typeID);

            if (typeSnapshot != nullptr)
            {
                // Choice 0 = shelf.
                // Choice 1 = pass.
                //
                // At -6 dB, use the pass filter.
                // Above -6 dB, restore the shelf.

                const float typeValue =
                    newGainDb > shelfGainThreshold
                        ? 0.0f
                        : 1.0f;

                setActualValue(
                    *typeSnapshot->parameter,
                    typeValue);
            }
        }
    }
}

// ================================================================
// DRIVE: Gain
// ================================================================

void QuickParameterMapper::updateDriveGain(
    GestureState& state,
    float amount)
{
    for (std::size_t clip = 0; clip < 2; ++clip)
    {
        const auto preID =
            clipID(clip, "Pre");

        auto* preSnapshot =
            findSnapshot(state, preID);

        if (preSnapshot == nullptr)
            continue;

        auto& preParameter =
            *preSnapshot->parameter;

        // --------------------------------------------------------
        // Pre-gain
        // --------------------------------------------------------

        const float minimumPreNormal =
            normalizedLimit(
                preParameter,
                minimumPreGainDb);

        const float maximumPreNormal =
            normalizedLimit(
                preParameter,
                maximumPreGainDb);

        const float newPreNormal =
            QuickGestureMath::apply(
                preSnapshot->startNormalized,
                amount,
                minimumPreNormal,
                maximumPreNormal,
                gainResponse);

        const float newPreDb =
            preParameter.convertFrom0to1(newPreNormal);

        setActualValue(
            preParameter,
            newPreDb);

        // --------------------------------------------------------
        // Post-gain, only when unlocked
        // --------------------------------------------------------

        if (state.clipLocked[clip])
            continue;

        auto* postSnapshot =
            findSnapshot(
                state,
                clipID(clip, "Post"));

        if (postSnapshot == nullptr)
            continue;

        auto& postParameter =
            *postSnapshot->parameter;

        // The formula is applied to the CHANGE in pre-gain,
        // not to the absolute pre-gain value.
        //
        // This preserves the user's existing post-gain offset.

        const float preGainChange =
            newPreDb - preSnapshot->startValue;

        const float postGainChange =
            postGainRatio * preGainChange;

        const float newPostDb =
            juce::jlimit(
                minimumPostGainDb,
                maximumPostGainDb,
                postSnapshot->startValue + postGainChange);

        setActualValue(
            postParameter,
            newPostDb);
    }
}

// ================================================================
// DRIVE: Bias and Tube
// ================================================================

void QuickParameterMapper::updateDriveParameter(
    GestureState& state,
    const juce::String& suffix,
    float amount)
{
    for (std::size_t clip = 0; clip < 2; ++clip)
    {
        const auto parameterID =
            clipID(clip, suffix);

        auto* snapshot =
            findSnapshot(state, parameterID);

        if (snapshot == nullptr)
            continue;

        auto& parameter = *snapshot->parameter;

        const float newNormalized =
            QuickGestureMath::apply(
                snapshot->startNormalized,
                amount,
                0.0f,
                1.0f,
                gainResponse);

        const float newValue =
            parameter.convertFrom0to1(newNormalized);

        setActualValue(parameter, newValue);
    }
}
