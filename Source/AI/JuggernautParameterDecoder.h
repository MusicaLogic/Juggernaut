// Pure-C++ inference for the trained parameter decoder.
// Requires generated JuggernautDecoderWeights.h from export_juggernaut_decoder.py.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include "JuggernautDecoderWeights.h"

namespace Juggernaut{

namespace juggernaut {
class ParameterDecoder final {
public:
    using Knobs = std::array<float, 4>; // normalized UI controls [0,1]
    using Latent = std::array<float, decoder_weights::kLatentDim>;
    using Parameters = std::array<float, decoder_weights::kOutputDim>; // model outputs [0,1]
    
    // Initial mapping: each knob sweeps one latent axis over observed training quantiles.
    // This is not a guarantee that the axes correspond to meaningful independent controls.
    static Latent knobsToLatent(const Knobs& knobs) noexcept {
        Latent z{};
        for (std::size_t i = 0; i < z.size(); ++i) {
            const float k = std::clamp(knobs[i], 0.0f, 1.0f);
            z[i] = decoder_weights::kLatentMin[i]
            + k * (decoder_weights::kLatentMax[i] - decoder_weights::kLatentMin[i]);
        }
        return z;
    }
    static Parameters decodeKnobs(const Knobs& knobs) noexcept {
        return decodeLatent(knobsToLatent(knobs));
    }
    static Parameters decodeLatent(const Latent& latent) noexcept {
        std::array<float, decoder_weights::kHiddenDim> h1{}, h2{};
        Parameters out{};
        denseGelu<4, decoder_weights::kHiddenDim>(latent, decoder_weights::kFc1Weight, decoder_weights::kFc1Bias, h1);
        denseGelu<decoder_weights::kHiddenDim, decoder_weights::kHiddenDim>(h1, decoder_weights::kFc2Weight, decoder_weights::kFc2Bias, h2);
        dense<decoder_weights::kHiddenDim, decoder_weights::kOutputDim>(h2, decoder_weights::kFc3Weight, decoder_weights::kFc3Bias, out);
        for (auto& v : out) v = 1.0f / (1.0f + std::exp(-std::clamp(v, -30.0f, 30.0f)));
        return out;
    }
private:
    static float gelu(float x) noexcept { return 0.5f * x * (1.0f + std::erf(x * 0.7071067811865475f)); }
    template <std::size_t In, std::size_t Out>
    static void dense(const std::array<float, In>& input, const std::array<float, In * Out>& weights,
                      const std::array<float, Out>& biases, std::array<float, Out>& output) noexcept {
        for (std::size_t o = 0; o < Out; ++o) {
            float sum = biases[o];
            for (std::size_t i = 0; i < In; ++i) sum += weights[o * In + i] * input[i];
            output[o] = sum; // PyTorch Linear weights are [out, in]
        }
    }
    template <std::size_t In, std::size_t Out>
    static void denseGelu(const std::array<float, In>& input, const std::array<float, In * Out>& weights,
                          const std::array<float, Out>& biases, std::array<float, Out>& output) noexcept {
        dense<In, Out>(input, weights, biases, output);
        for (auto& v : output) v = gelu(v);
    }
};
} // namespace juggernaut

}
