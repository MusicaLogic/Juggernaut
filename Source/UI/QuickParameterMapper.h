/*
  ==============================================================================

    QuickParameterMapper.h
    Created: 5 Nov 2026 6:27:24am
    Author:  Maximos Kaliakatsos-Papakostas

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "QuickGestureMath.h"
#include <array>
#include <vector>

namespace Juggernaut{

class QuickParameterMapper
{
    public:
    enum class Control
    {
        preLow,
        preMid,
        preHigh,
        
        driveGain,
        driveBias,
        driveTube,
        
        postLow,
        postMid,
        postHigh,
        
        count
    };
    
    explicit QuickParameterMapper(
                                  juce::AudioProcessorValueTreeState& apvts);
    
    // Call when the TouchBand gesture begins.
    void beginGesture(Control control);
    
    // amount must be in [-1, 1].
    // Positive = up, negative = down.
    void updateGesture(Control control, float amount);
    void updateGestureIncremental(Control control, float amount);
    
    // Call when the TouchBand gesture ends.
    void endGesture(Control control);
    
    // Visualization function
    float getVisualizationValue(Control control) const;
    
    float getValue(const juce::String& parameterID) const;
    float getEdgeEQValue(std::size_t eqIndex, bool isHigh) const;
    float getMidEQValue(std::size_t eqIndex) const;
    
    bool isFilterPass(
                      std::size_t eqIndex,
                      bool isHigh) const;
    
    void setFilterPass(
                       std::size_t eqIndex,
                       bool isHigh,
                       bool shouldPass);
    
    private:
    using Parameter = juce::RangedAudioParameter;
    
    struct ParameterSnapshot
    {
        juce::String id;
        Parameter* parameter = nullptr;
        float startValue = 0.0f;
        float startNormalized = 0.0f;
    };
    
    struct GestureState
    {
        bool active = false;
        
        std::vector<ParameterSnapshot> parameters;
        
        // Lock state is captured at gesture start.
        std::array<bool, 2> clipLocked { true, true };
    };
    
    static constexpr std::size_t numControls =
    static_cast<std::size_t>(Control::count);
    
    juce::AudioProcessorValueTreeState& apvts;
    
    std::array<GestureState, numControls> gestures;
    
    // ------------------------------------------------------------
    // Gesture setup
    // ------------------------------------------------------------
    
    static std::size_t getControlIndex(Control control);
    
    void addSnapshot(
                     GestureState& state,
                     const juce::String& parameterID);
    
    void addEQSnapshots(
                        GestureState& state,
                        std::size_t eqIndex,
                        const juce::String& bandName,
                        bool includeType);
    
    void configureGesture(
                          Control control,
                          GestureState& state);
    
    ParameterSnapshot* findSnapshot(
                                    GestureState& state,
                                    const juce::String& parameterID);
    
    const ParameterSnapshot* findSnapshot(
                                          const GestureState& state,
                                          const juce::String& parameterID) const;
    
    // ------------------------------------------------------------
    // Parameter helpers
    // ------------------------------------------------------------
    
    static juce::String eqID(
                             std::size_t eqIndex,
                             const juce::String& suffix);
    
    static juce::String clipID(
                               std::size_t clipIndex,
                               const juce::String& suffix);
    
    static float normalizedLimit(
                                 Parameter& parameter,
                                 float actualValue);
    
    static float applyToward(
                             float startNormalized,
                             float gesture,
                             float minimumNormalized,
                             float maximumNormalized,
                             QuickGestureMath::Response response);
    
    void setActualValue(
                        Parameter& parameter,
                        float actualValue);
    
    // ------------------------------------------------------------
    // Mapping implementations
    // ------------------------------------------------------------
    
    void updateEQControl(
                         Control control,
                         GestureState& state,
                         float amount);
    
    void updateDriveGain(
                         GestureState& state,
                         float amount);
    
    void updateDriveParameter(
                              GestureState& state,
                              const juce::String& suffix,
                              float amount);
};

}
