#pragma once

#include <JuceHeader.h>
#include <algorithm>
#include <array>
#include <cmath>
#include "JuggernautParameterDecoder.h"

namespace Juggernaut{

static float mapEQGain(float value)
{
    // Training [0,1] -> APVTS [0,0.75]
    // Actual gain: [-12,+6] dB
    return value * 0.75f;
}

static float mapEQQ(float value)
{
    // Training [0,1] -> APVTS [0,1/11]
    // Actual Q: [0.1,1.0]
    return value / 11.0f;
}

// Maps the 33-value training vector into APVTS normalized values.
// Vector order: EQ1(9), Clipper1(3), EQ2(9), Clipper2(3), EQ3(9).
namespace juggernaut
{
class DecoderParameterMapper final
{
public:
    using Parameters = ParameterDecoder::Parameters;
    
    static bool applyToAPVTS(juce::AudioProcessorValueTreeState& apvts,
                             const Parameters& rawValues)
    {
        for (const auto value : rawValues)
            if (!std::isfinite(value))
                return false;
        
        Parameters v = rawValues;
        for (auto& value : v)
            value = std::clamp(value, 0.0f, 1.0f);
        
        bool allFound = true;
        const auto set = [&apvts, &allFound](const juce::String& id, float value)
        {
            if (auto* parameter = apvts.getParameter(id))
                parameter->setValueNotifyingHost(std::clamp(value, 0.0f, 1.0f));
            else
                allFound = false;
        };
        
        std::size_t i = 0;
        
        const auto applyEQ = [&](int number)
        {
            const juce::String prefix = "eq" + juce::String(number);
            const auto band = [&](const juce::String& name, float lo, float hi)
            {
                const float f = lo + v[i++] * (hi - lo);
                //                const float gain = v[i++];
                //                const float q = v[i++];
                const float rawGain = v[i++];
                const float rawQ = v[i++];
                set(prefix + name + "Frequency", f);
                //                set(prefix + name + "Gain", gain);
                //                set(prefix + name + "Q", q);
                set(prefix + name + "Gain", mapEQGain(rawGain));
                set(prefix + name + "Q", mapEQQ(rawQ));
                return rawGain;
            };
            
            // These frequency ranges match ExperimentRenderer.cpp.
            const float leftGain = band("Left",   0.0f, 0.25f);
            band("Middle", 0.25f, 0.60f);
            const float rightGain = band("Right",  0.60f, 1.00f);
            
            // Below or at -6 dB, replace the outer shelf with a pass filter.
            constexpr float shelfThreshold = 1.0f / 3.0f;
            
            set(prefix + "LeftType",
                leftGain <= shelfThreshold ? 1.0f : 0.0f);
            set(prefix + "RightType",
                rightGain <= shelfThreshold ? 1.0f : 0.0f);
            
            //            // Fixed experimental conditions: filter types, not shelves.
            //            set(prefix + "LeftType", 0.0f);
            //            set(prefix + "RightType", 0.0f);
        };
        
        applyEQ(1);
        
        set("clip1Pre",  v[i++]);
        set("clip1Bias", v[i++]);
        set("clip1Tube", v[i++]);
        //        set("clip1Post", v[i++]);
        set("clip1Lock", 1.0f);
        
        applyEQ(2);
        
        set("clip2Pre",  v[i++]);
        set("clip2Bias", v[i++]);
        set("clip2Tube", v[i++]);
        // clip2Post is not one of the 33 training dimensions.
        set("clip2Lock", 1.0f);
        
        applyEQ(3);
        
        jassert(i == v.size());
        return allFound;
    }
    
    static bool applyKnobs(juce::AudioProcessorValueTreeState& apvts,
                           const ParameterDecoder::Knobs& knobs)
    {
        return applyToAPVTS(apvts, ParameterDecoder::decodeKnobs(knobs));
    }
};
} // namespace juggernaut

}
