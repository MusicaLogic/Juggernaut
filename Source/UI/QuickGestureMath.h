/*
  ==============================================================================

    QuickGestureMath.h
    Created: 4 Nov 2026 3:23:52pm
    Author:  Maximos Kaliakatsos-Papakostas

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <cmath>

namespace Juggernaut{

class QuickGestureMath
{
    public:
    struct Response
    {
        float positiveStrength;
        float negativeStrength;
        
        constexpr Response(
                           float positive = 0.32f,
                           float negative = 0.32f)
        : positiveStrength(positive),
        negativeStrength(negative)
        {
        }
    };
    
    static float apply(
                       float startValue,
                       float gesture,
                       float minimum = 0.0f,
                       float maximum = 1.0f,
                       Response response = Response())
    {
        const float n = juce::jlimit(
                                     minimum, maximum, startValue);
        
        const float g = juce::jlimit(-1.0f, 1.0f, gesture);
        
        if (std::abs(g) < 0.0001f)
            return n;
        
        if (g > 0.0f)
        {
            const float fraction =
            1.0f - std::exp(
                            -response.positiveStrength * g);
            
            return n + (maximum - n) * fraction;
        }
        
        const float fraction =
        1.0f - std::exp(
                        response.negativeStrength * g);
        
        return n - (n - minimum) * fraction;
    }
};

}
