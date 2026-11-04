// APVTS mapping helper. Parameter IDs MUST match the 33 training-vector columns exactly.
#pragma once
#include <algorithm>
#include <array>
#include <string_view>
#include <juce_audio_processors/juce_audio_processors.h>
#include "JuggernautParameterDecoder.h"

namespace juggernaut {
class ParameterDecoderAPVTS final {
public:
    using ParameterIDs = std::array<std::string_view, 33>;

    // Assumes model outputs already correspond to APVTS normalized values [0,1].
    // Call from UI/control code, not processBlock().
    static bool apply(juce::AudioProcessorValueTreeState& apvts,
                      const ParameterDecoder::Parameters& values,
                      const ParameterIDs& ids) {
        bool allFound = true;
        for (std::size_t i = 0; i < ids.size(); ++i) {
            auto* p = apvts.getParameter(juce::String::fromUTF8(ids[i].data(), static_cast<int>(ids[i].size())));
            if (p == nullptr) { allFound = false; continue; }
            p->setValueNotifyingHost(std::clamp(values[i], 0.0f, 1.0f));
        }
        return allFound;
    }
    static bool applyKnobs(juce::AudioProcessorValueTreeState& apvts,
                           const ParameterDecoder::Knobs& knobs,
                           const ParameterIDs& ids) {
        return apply(apvts, ParameterDecoder::decodeKnobs(knobs), ids);
    }
};
} // namespace juggernaut
