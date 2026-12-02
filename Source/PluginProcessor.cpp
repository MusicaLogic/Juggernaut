/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace Juggernaut{

//==============================================================================
// Frequency constraints
namespace
{
constexpr float minFrequency = 20.0f;
constexpr float maxFrequency = 20000.0f;
constexpr float minimumFrequencySeparation = 10.0f;

constexpr std::size_t numEQs = 3;
constexpr std::size_t numClippers = 2;

juce::String eqID(std::size_t eq, const char* name)
{
    return "eq" + juce::String(static_cast<int>(eq + 1)) + name;
}
//    juce::ParameterID eqID(
//        std::size_t eq,
//        const char* suffix)
//    {
//        return {
//            "eq" + juce::String(eq + 1) + suffix,
//            1
//        };
//    }

juce::String clipID(std::size_t clip, const char* name)
{
    return "clip" + juce::String(static_cast<int>(clip + 1)) + name;
}


float getEffectivePostGainDb(
                             float preGainDb,
                             float storedPostGainDb,
                             bool locked)
{
    if (locked)
        return exp(3.1789535 - 0.05*preGainDb) - 24;
    //            return -16.0f * (preGainDb / 48.0f);
    
    return storedPostGainDb;
}

}

//==============================================================================
JuggernautAudioProcessor::JuggernautAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
: AudioProcessor(
                 BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
                 .withInput ("Input", juce::AudioChannelSet::stereo(), true)
#endif
                 .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
#endif
                 ),
apvts(*this, nullptr, "Parameters", createParameterLayout())
#else
: AudioProcessor(),
apvts(*this, nullptr, "Parameters", createParameterLayout())
#endif
{
    // All parameters are listened to through the single APVTS.
    for (std::size_t eq = 0; eq < numEQs; ++eq)
    {
        for (const char* suffix : {
            "LeftFrequency", "LeftGain", "LeftQ", "LeftType",
            "MiddleFrequency", "MiddleGain", "MiddleQ",
            "RightFrequency", "RightGain", "RightQ", "RightType"
        })
        {
            apvts.addParameterListener(eqID(eq, suffix), this);
        }
    }
    
    for (std::size_t clip = 0; clip < numClippers; ++clip)
    {
        for (const char* suffix : { "Pre", "Bias", "Tube", "Post", "Lock" })
            apvts.addParameterListener(clipID(clip, suffix), this);
    }
}

JuggernautAudioProcessor::~JuggernautAudioProcessor()
{
    for (std::size_t eq = 0; eq < numEQs; ++eq)
    {
        for (const char* suffix : {
            "LeftFrequency", "LeftGain", "LeftQ", "LeftType",
            "MiddleFrequency", "MiddleGain", "MiddleQ",
            "RightFrequency", "RightGain", "RightQ", "RightType"
        })
        {
            apvts.removeParameterListener(eqID(eq, suffix), this);
        }
    }
    
    for (std::size_t clip = 0; clip < numClippers; ++clip)
    {
        for (const char* suffix : { "Pre", "Bias", "Tube", "Post", "Lock" })
            apvts.removeParameterListener(clipID(clip, suffix), this);
    }
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout
JuggernautAudioProcessor::createParameterLayout()
{
    using Parameter = juce::AudioParameterFloat;
    using Choice = juce::AudioParameterChoice;
    using Bool = juce::AudioParameterBool;
    
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    
    constexpr float minGain = -12.0f;
    constexpr float maxGain = 12.0f;
    constexpr float minQ = 0.1f;
    constexpr float maxQ = 2.0f;;
    constexpr float frequencySkew = 0.25f;
    
    auto frequencyAttributes = []
    {
        return juce::AudioParameterFloatAttributes()
            .withLabel("Hz")
            .withStringFromValueFunction(
                                         [] (float value, int)
                                         {
                                             return juce::String(value, 1) + " Hz";
                                         });
    };
    
    auto gainAttributes = []
    {
        return juce::AudioParameterFloatAttributes()
            .withLabel("dB")
            .withStringFromValueFunction(
                                         [] (float value, int)
                                         {
                                             return juce::String(value, 2) + " dB";
                                         });
    };
    
    auto qAttributes = []
    {
        return juce::AudioParameterFloatAttributes()
            .withLabel("Q")
            .withStringFromValueFunction(
                                         [] (float value, int)
                                         {
                                             return juce::String(value, 3);
                                         });
    };
    
    // Three independent ParaNormalEQ stages.
    for (std::size_t eq = 0; eq < numEQs; ++eq)
    {
        const auto prefix = "EQ " + juce::String(static_cast<int>(eq + 1)) + " ";
        
        layout.add(std::make_unique<Parameter>(
                                               juce::ParameterID { eqID(eq, "LeftFrequency"), 1},
                                               prefix + "Left Frequency",
                                               juce::NormalisableRange<float>(
                                                                              minFrequency, maxFrequency, 0.01f, frequencySkew),
                                               100.0f,
                                               frequencyAttributes()));
        
        layout.add(std::make_unique<Parameter>(
                                               juce::ParameterID { eqID(eq, "LeftGain"), 1},
                                               prefix + "Left Gain",
                                               juce::NormalisableRange<float>(minGain, maxGain, 0.01f),
                                               0.0f,
                                               gainAttributes()));
        
        layout.add(std::make_unique<Parameter>(
                                               juce::ParameterID { eqID(eq, "LeftQ"), 1},
                                               prefix + "Left Q",
                                               juce::NormalisableRange<float>(minQ, maxQ, 0.001f),
                                               0.707f,
                                               qAttributes()));
        
        layout.add(std::make_unique<Choice>(
                                            juce::ParameterID { eqID(eq, "LeftType"), 1},
                                            prefix + "Left Type",
                                            juce::StringArray { "Low Shelf", "High Pass" },
                                            0));
        
        layout.add(std::make_unique<Parameter>(
                                               juce::ParameterID { eqID(eq, "MiddleFrequency"), 1},
                                               prefix + "Middle Frequency",
                                               juce::NormalisableRange<float>(
                                                                              minFrequency, maxFrequency, 0.01f, frequencySkew),
                                               1000.0f,
                                               frequencyAttributes()));
        
        layout.add(std::make_unique<Parameter>(
                                               juce::ParameterID { eqID(eq, "MiddleGain"), 1},
                                               prefix + "Middle Gain",
                                               juce::NormalisableRange<float>(minGain, maxGain, 0.01f),
                                               0.0f,
                                               gainAttributes()));
        
        layout.add(std::make_unique<Parameter>(
                                               juce::ParameterID { eqID(eq, "MiddleQ"), 1},
                                               prefix + "Middle Q",
                                               juce::NormalisableRange<float>(minQ, maxQ, 0.001f),
                                               0.707f,
                                               qAttributes()));
        
        layout.add(std::make_unique<Parameter>(
                                               juce::ParameterID { eqID(eq, "RightFrequency"), 1},
                                               prefix + "Right Frequency",
                                               juce::NormalisableRange<float>(
                                                                              minFrequency, maxFrequency, 0.01f, frequencySkew),
                                               8000.0f,
                                               frequencyAttributes()));
        
        layout.add(std::make_unique<Parameter>(
                                               juce::ParameterID { eqID(eq, "RightGain"), 1},
                                               prefix + "Right Gain",
                                               juce::NormalisableRange<float>(minGain, maxGain, 0.01f),
                                               0.0f,
                                               gainAttributes()));
        
        layout.add(std::make_unique<Parameter>(
                                               juce::ParameterID { eqID(eq, "RightQ"), 1},
                                               prefix + "Right Q",
                                               juce::NormalisableRange<float>(minQ, maxQ, 0.001f),
                                               0.707f,
                                               qAttributes()));
        
        layout.add(std::make_unique<Choice>(
                                            juce::ParameterID { eqID(eq, "RightType"), 1},
                                            prefix + "Right Type",
                                            juce::StringArray { "High Shelf", "Low Pass" },
                                            0));
    }
    
    // Two independent HypeClipper stages.
    for (std::size_t clip = 0; clip < numClippers; ++clip)
    {
        const auto prefix =
        "HypeClipper " + juce::String(static_cast<int>(clip + 1)) + " ";
        
        layout.add(std::make_unique<Parameter>(
                                               juce::ParameterID { clipID(clip, "Pre"), 1 },
                                               prefix + "Pre",
                                               juce::NormalisableRange<float>(0.0f, 48.0f, 0.01f),
                                               0.0f));
        
        layout.add(std::make_unique<Parameter>(
                                               juce::ParameterID { clipID(clip, "Bias"), 1 },
                                               prefix + "Bias",
                                               juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
                                               0.0f));
        
        layout.add(std::make_unique<Parameter>(
                                               juce::ParameterID { clipID(clip, "Tube"), 1 },
                                               prefix + "Tube",
                                               juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
                                               0.5f));
        
        layout.add(std::make_unique<Parameter>(
                                               juce::ParameterID { clipID(clip, "Post"), 1 },
                                               prefix + "Post",
                                               juce::NormalisableRange<float>(-30.0f, 0.0f, 0.001f),
                                               0.0f));
        
        layout.add(std::make_unique<Bool>(
                                          juce::ParameterID { clipID(clip, "Lock"), 1 },
                                          prefix + "Lock",
                                          true));
    }
    
    return layout;
}

//==============================================================================
const juce::String JuggernautAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool JuggernautAudioProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool JuggernautAudioProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

bool JuggernautAudioProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

double JuggernautAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

//==============================================================================
int JuggernautAudioProcessor::getNumPrograms()
{
    return 1;
}

int JuggernautAudioProcessor::getCurrentProgram()
{
    return 0;
}

void JuggernautAudioProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String JuggernautAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void JuggernautAudioProcessor::changeProgramName(
                                                 int index,
                                                 const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

//==============================================================================
void JuggernautAudioProcessor::prepareToPlay(
                                             double sampleRate,
                                             int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);
    
    for (auto& eq : parametricEQ1_)
        eq.prepare(sampleRate);
    
    for (auto& eq : parametricEQ2_)
        eq.prepare(sampleRate);
    
    for (auto& eq : parametricEQ3_)
        eq.prepare(sampleRate);
    
    hypeClipper1.prepare(sampleRate, getTotalNumInputChannels());
    hypeClipper2.prepare(sampleRate, getTotalNumInputChannels());
    
    for (auto& inputSpectrumAnalyzer : inputSpectrumAnalyzers) {
        inputSpectrumAnalyzer.setSampleRate(sampleRate);
        inputSpectrumAnalyzer.reset();
    }
    for (auto& outputSpectrumAnalyzer : outputSpectrumAnalyzers) {
        outputSpectrumAnalyzer.setSampleRate(sampleRate);
        outputSpectrumAnalyzer.reset();
    }
    //    inputSpectrumAnalyzer.setSampleRate(sampleRate);
    //    outputSpectrumAnalyzer.setSampleRate(sampleRate);
    //
    //    inputSpectrumAnalyzer.reset();
    //    outputSpectrumAnalyzer.reset();
    
    updateDSPFromParameters();
    parametersChanged.store(false, std::memory_order_release);
}

void JuggernautAudioProcessor::releaseResources()
{
}

//==============================================================================
#ifndef JucePlugin_PreferredChannelConfigurations
bool JuggernautAudioProcessor::isBusesLayoutSupported(
                                                      const BusesLayout& layouts) const
{
#if JucePlugin_IsMidiEffect
    juce::ignoreUnused(layouts);
    return true;
#else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    
#if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet()
        != layouts.getMainInputChannelSet())
        return false;
#endif
    
    return true;
#endif
}
#endif

//==============================================================================
void JuggernautAudioProcessor::processBlock(
                                            juce::AudioBuffer<float>& buffer,
                                            juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    
    juce::ScopedNoDenormals noDenormals;
    
    if (parametersChanged.exchange(false, std::memory_order_acq_rel))
    {
        updateDSPFromParameters();
        sendChangeMessage();
    }
    
    const auto totalNumInputChannels = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();
    
    for (int channel = totalNumInputChannels;
         channel < totalNumOutputChannels;
         ++channel)
    {
        buffer.clear(channel, 0, buffer.getNumSamples());
    }
    
    // Input spectrum.
    //    if (buffer.getNumChannels() > 0)
    //    {
    //        inputSpectrumAnalyzer.processBlock(
    //            buffer.getReadPointer(0),
    //            buffer.getNumSamples());
    //    }
    
    // -----------------------------------------------------------------
    // Juggernaut signal chain:
    //
    // EQ1 -> HypeClipper1 -> EQ2 -> HypeClipper2 -> EQ3
    // -----------------------------------------------------------------
    
    const auto numSamples =
    static_cast<std::size_t>(buffer.getNumSamples());
    
    const auto numChannels =
    std::min(
             static_cast<std::size_t>(buffer.getNumChannels()),
             NumChannels);
    
    inputSpectrumAnalyzers[0].processBlock(
                                           buffer.getReadPointer(0),
                                           buffer.getNumSamples());
    for (int channel = 0; channel < static_cast<int>(numChannels); ++channel)
    {
        parametricEQ1_[static_cast<std::size_t>(channel)].process(
                                                                  buffer.getWritePointer(channel), numSamples);
    }
    outputSpectrumAnalyzers[0].processBlock(
                                            buffer.getReadPointer(0),
                                            buffer.getNumSamples());
    
    {
        float* channelPointers[2] = {};
        for (int channel = 0;
             channel < static_cast<int>(numChannels);
             ++channel)
        {
            channelPointers[channel] =
            buffer.getWritePointer(channel);
        }
        
        hypeClipper1.processWithLevels(
                                       channelPointers,
                                       static_cast<int>(numChannels),
                                       buffer.getNumSamples());
    }
    
    inputSpectrumAnalyzers[1].processBlock(
                                           buffer.getReadPointer(0),
                                           buffer.getNumSamples());
    for (int channel = 0; channel < static_cast<int>(numChannels); ++channel)
    {
        parametricEQ2_[static_cast<std::size_t>(channel)].process(
                                                                  buffer.getWritePointer(channel), numSamples);
    }
    outputSpectrumAnalyzers[1].processBlock(
                                            buffer.getReadPointer(0),
                                            buffer.getNumSamples());
    
    {
        float* channelPointers[2] = {};
        for (int channel = 0;
             channel < static_cast<int>(numChannels);
             ++channel)
        {
            channelPointers[channel] =
            buffer.getWritePointer(channel);
        }
        
        hypeClipper2.processWithLevels(
                                       channelPointers,
                                       static_cast<int>(numChannels),
                                       buffer.getNumSamples());
    }
    
    inputSpectrumAnalyzers[2].processBlock(
                                           buffer.getReadPointer(0),
                                           buffer.getNumSamples());
    for (int channel = 0; channel < static_cast<int>(numChannels); ++channel)
    {
        parametricEQ3_[static_cast<std::size_t>(channel)].process(
                                                                  buffer.getWritePointer(channel), numSamples);
    }
    outputSpectrumAnalyzers[2].processBlock(
                                            buffer.getReadPointer(0),
                                            buffer.getNumSamples());
    
    // These currently represent the levels of the final HypeClipper
    // stage, which is useful as a simple diagnostic meter.
    inputLevelDb.store(
                       hypeClipper1.getInputLevelDb(),
                       std::memory_order_relaxed);
    
    outputLevelDb.store(
                        hypeClipper2.getOutputLevelDb(),
                        std::memory_order_relaxed);
    
    for (std::size_t eq = 0; eq < numEQs; ++eq)
    {
        spectrumData[eq].publishInput(
                                      inputSpectrumAnalyzers[eq].getSpectrum());
        
        spectrumData[eq].publishOutput(
                                       outputSpectrumAnalyzers[eq].getSpectrum());
    }
    
    //    // Output spectrum.
    //    if (buffer.getNumChannels() > 0)
    //    {
    //        outputSpectrumAnalyzer.processBlock(
    //            buffer.getReadPointer(0),
    //            buffer.getNumSamples());
    //    }
    //
    //    spectrumData.publishInput(
    //        inputSpectrumAnalyzer.getSpectrum());
    //
    //    spectrumData.publishOutput(
    //        outputSpectrumAnalyzer.getSpectrum());
}

//==============================================================================
void JuggernautAudioProcessor::parameterChanged(
                                                const juce::String& parameterID,
                                                float newValue)
{
    juce::ignoreUnused(parameterID, newValue);
    
    // Do not touch the DSP from the APVTS callback.
    // processBlock() applies all changes at a safe point.
    parametersChanged.store(true, std::memory_order_release);
}

////==============================================================================
//void JuggernautAudioProcessor::enforceFrequencyOrdering()
//{
//    auto enforceForEQ = [this](std::size_t eq)
//    {
//        auto getFrequency = [this, eq](const char* suffix)
//        {
//            return apvts.getRawParameterValue(
//                eqID(eq, suffix))->load();
//        };
//
//        auto setFrequency = [this, eq](const char* suffix, float frequency)
//        {
//            if (auto* parameter =
//                    apvts.getParameter(eqID(eq, suffix)))
//            {
//                parameter->setValueNotifyingHost(
//                    parameter->convertTo0to1(frequency));
//            }
//        };
//
//        float leftFrequency = getFrequency("LeftFrequency");
//        float middleFrequency = getFrequency("MiddleFrequency");
//        float rightFrequency = getFrequency("RightFrequency");
//
//        if (leftFrequency >
//            middleFrequency - minimumFrequencySeparation)
//        {
//            leftFrequency = juce::jmax(
//                middleFrequency - minimumFrequencySeparation,
//                minFrequency);
//
//            setFrequency("LeftFrequency", leftFrequency);
//        }
//
//        if (rightFrequency <
//            middleFrequency + minimumFrequencySeparation)
//        {
//            rightFrequency = juce::jmin(
//                middleFrequency + minimumFrequencySeparation,
//                maxFrequency);
//
//            setFrequency("RightFrequency", rightFrequency);
//        }
//
//        const float minimumMiddle =
//            leftFrequency + minimumFrequencySeparation;
//
//        const float maximumMiddle =
//            rightFrequency - minimumFrequencySeparation;
//
//        if (minimumMiddle <= maximumMiddle)
//        {
//            if (middleFrequency < minimumMiddle)
//            {
//                middleFrequency = minimumMiddle;
//                setFrequency("MiddleFrequency", middleFrequency);
//            }
//            else if (middleFrequency > maximumMiddle)
//            {
//                middleFrequency = maximumMiddle;
//                setFrequency("MiddleFrequency", middleFrequency);
//            }
//        }
//    };
//
//    for (std::size_t eq = 0; eq < numEQs; ++eq)
//        enforceForEQ(eq);
//}

void JuggernautAudioProcessor::enforceFrequencyOrdering(
                                                        std::size_t eqIndex)
{
    auto getFrequency = [this, eqIndex](const char* suffix) -> float
    {
        return apvts.getRawParameterValue(
                                          eqID(eqIndex, suffix))->load();
    };
    
    auto setFrequency = [this, eqIndex](
                                        const char* suffix,
                                        float frequency)
    {
        if (auto* parameter =
            apvts.getParameter(eqID(eqIndex, suffix)))
        {
            parameter->setValueNotifyingHost(
                                             parameter->convertTo0to1(frequency));
        }
    };
    
    float leftFrequency   = getFrequency("LeftFrequency");
    float middleFrequency = getFrequency("MiddleFrequency");
    float rightFrequency  = getFrequency("RightFrequency");
    
    // ------------------------------------------------------------
    // Left must remain below middle.
    // ------------------------------------------------------------
    
    if (leftFrequency >
        middleFrequency - minimumFrequencySeparation)
    {
        leftFrequency =
        juce::jmax(
                   middleFrequency - minimumFrequencySeparation,
                   minFrequency);
        
        setFrequency(
                     "LeftFrequency",
                     leftFrequency);
    }
    
    // ------------------------------------------------------------
    // Right must remain above middle.
    // ------------------------------------------------------------
    
    if (rightFrequency <
        middleFrequency + minimumFrequencySeparation)
    {
        rightFrequency =
        juce::jmin(
                   middleFrequency + minimumFrequencySeparation,
                   maxFrequency);
        
        setFrequency(
                     "RightFrequency",
                     rightFrequency);
    }
    
    // ------------------------------------------------------------
    // Middle must remain between left and right.
    // ------------------------------------------------------------
    
    const float minimumMiddle =
    leftFrequency + minimumFrequencySeparation;
    
    const float maximumMiddle =
    rightFrequency - minimumFrequencySeparation;
    
    if (minimumMiddle <= maximumMiddle)
    {
        if (middleFrequency < minimumMiddle)
        {
            middleFrequency = minimumMiddle;
            
            setFrequency(
                         "MiddleFrequency",
                         middleFrequency);
        }
        else if (middleFrequency > maximumMiddle)
        {
            middleFrequency = maximumMiddle;
            
            setFrequency(
                         "MiddleFrequency",
                         middleFrequency);
        }
    }
}

////==============================================================================
//EQState JuggernautAudioProcessor::makeEQStateFromParameters() const
//{
//    // This legacy no-index form represents EQ1.
//    // Prefer getEQState(eqIndex) in the header revision below.
//    EQState state;
//
//    const auto f = [this](const char* suffix) -> float
//    {
//        return apvts.getRawParameterValue(
//            eqID(0, suffix))->load();
//    };
//
//    const auto c = [this](const char* suffix) -> int
//    {
//        return static_cast<int>(
//            apvts.getRawParameterValue(
//                eqID(0, suffix))->load());
//    };
//
//    state.bands[0] = {
//        EQBandRole::left,
//        c("LeftType") == 0
//            ? EQBandType::lowShelf
//            : EQBandType::highPass,
//        f("LeftFrequency"),
//        f("LeftGain"),
//        f("LeftQ"),
//        true
//    };
//
//    state.bands[1] = {
//        EQBandRole::middle,
//        EQBandType::bell,
//        f("MiddleFrequency"),
//        f("MiddleGain"),
//        f("MiddleQ"),
//        true
//    };
//
//    state.bands[2] = {
//        EQBandRole::right,
//        c("RightType") == 0
//            ? EQBandType::highShelf
//            : EQBandType::lowPass,
//        f("RightFrequency"),
//        f("RightGain"),
//        f("RightQ"),
//        true
//    };
//
//    return state;
//}

EQState JuggernautAudioProcessor::makeEQStateFromParameters(
                                                            std::size_t eqIndex) const
{
    EQState state;
    
    const auto f = [this, eqIndex](const char* suffix) -> float
    {
        return apvts.getRawParameterValue(
                                          eqID(eqIndex, suffix))->load();
    };
    
    const auto c = [this, eqIndex](const char* suffix) -> int
    {
        return static_cast<int>(
                                apvts.getRawParameterValue(
                                                           eqID(eqIndex, suffix))->load());
    };
    
    // ------------------------------------------------------------
    // Left band
    // ------------------------------------------------------------
    
    state.bands[0] =
    {
        EQBandRole::left,
        
        c("LeftType") == 0
        ? EQBandType::lowShelf
        : EQBandType::highPass,
        
        f("LeftFrequency"),
        f("LeftGain"),
        f("LeftQ"),
        true
    };
    
    // ------------------------------------------------------------
    // Middle band
    // ------------------------------------------------------------
    
    state.bands[1] =
    {
        EQBandRole::middle,
        EQBandType::bell,
        
        f("MiddleFrequency"),
        f("MiddleGain"),
        f("MiddleQ"),
        true
    };
    
    // ------------------------------------------------------------
    // Right band
    // ------------------------------------------------------------
    
    state.bands[2] =
    {
        EQBandRole::right,
        
        c("RightType") == 0
        ? EQBandType::highShelf
        : EQBandType::lowPass,
        
        f("RightFrequency"),
        f("RightGain"),
        f("RightQ"),
        true
    };
    
    return state;
}

//==============================================================================
void JuggernautAudioProcessor::updateDSPFromParameters()
{
    enforceFrequencyOrdering(0);
    enforceFrequencyOrdering(1);
    enforceFrequencyOrdering(2);
    
    const auto state1 = getEQState(0);
    const auto state2 = getEQState(1);
    const auto state3 = getEQState(2);
    
    auto updateEQ =
    [](
       auto& eqChannels,
       const EQState& state)
    {
        for (std::size_t band = 0;
             band < ParametricEQ::NumBands;
             ++band)
        {
            const auto& b = state.bands[band];
            
            for (auto& eq : eqChannels)
            {
                eq.setFrequency(
                                band,
                                b.frequency);
                
                eq.setGain(
                           band,
                           b.enabled ? b.gain : 0.0f);
                
                eq.setQ(
                        band,
                        b.q);
                
                eq.setType(
                           band,
                           b.type);
            }
        }
    };
    
    updateEQ(parametricEQ1_, state1);
    updateEQ(parametricEQ2_, state2);
    updateEQ(parametricEQ3_, state3);
    
    // HypeClipper 1
    const float clip1Pre =
    apvts.getRawParameterValue("clip1Pre")->load();
    
    const float clip1Bias =
    apvts.getRawParameterValue("clip1Bias")->load();
    
    const float clip1Tube =
    apvts.getRawParameterValue("clip1Tube")->load();
    
    const float clip1Post =
    apvts.getRawParameterValue("clip1Post")->load();
    
    hypeClipper1.setPreGain(
                            juce::Decibels::decibelsToGain(clip1Pre));
    
    hypeClipper1.setBias(clip1Bias);
    
    hypeClipper1.setSagDepth(
                             0.99f * clip1Tube);
    
    hypeClipper1.setPostGain(
                             juce::Decibels::decibelsToGain(clip1Post));
    
    // HypeClipper 2
    const float clip2Pre =
    apvts.getRawParameterValue("clip2Pre")->load();
    
    const float clip2Bias =
    apvts.getRawParameterValue("clip2Bias")->load();
    
    const float clip2Tube =
    apvts.getRawParameterValue("clip2Tube")->load();
    
    const float clip2Post =
    apvts.getRawParameterValue("clip2Post")->load();
    
    hypeClipper2.setPreGain(
                            juce::Decibels::decibelsToGain(clip2Pre));
    
    hypeClipper2.setBias(clip2Bias);
    
    hypeClipper2.setSagDepth(
                             0.99f * clip2Tube);
    
    hypeClipper2.setPostGain(
                             juce::Decibels::decibelsToGain(clip2Post));
}

//==============================================================================
EQState JuggernautAudioProcessor::getEQState(
                                             std::size_t eqIndex) const
{
    jassert(eqIndex < 3);
    
    return makeEQStateFromParameters(eqIndex);
}

void JuggernautAudioProcessor::setEQState(
                                          std::size_t eqIndex,
                                          const EQState& state)
{
    jassert(eqIndex < numEQs);
    
    auto setFloat =
    [this, eqIndex](const char* suffix, float value)
    {
        if (auto* parameter =
            apvts.getParameter(eqID(eqIndex, suffix)))
        {
            parameter->setValueNotifyingHost(
                                             parameter->convertTo0to1(value));
        }
    };
    
    auto setChoice =
    [this, eqIndex](const char* suffix, int index)
    {
        if (auto* parameter =
            apvts.getParameter(eqID(eqIndex, suffix)))
        {
            parameter->setValueNotifyingHost(
                                             parameter->convertTo0to1(
                                                                      static_cast<float>(index)));
        }
    };
    
    // ------------------------------------------------------------
    // Left band
    // ------------------------------------------------------------
    
    const auto& left = state.bands[0];
    
    setFloat(
             "LeftFrequency",
             left.frequency);
    
    setFloat(
             "LeftGain",
             left.gain);
    
    setFloat(
             "LeftQ",
             left.q);
    
    setChoice(
              "LeftType",
              left.type == EQBandType::lowShelf ? 0 : 1);
    
    // ------------------------------------------------------------
    // Middle band
    // ------------------------------------------------------------
    
    const auto& middle = state.bands[1];
    
    setFloat(
             "MiddleFrequency",
             middle.frequency);
    
    setFloat(
             "MiddleGain",
             middle.gain);
    
    setFloat(
             "MiddleQ",
             middle.q);
    
    // ------------------------------------------------------------
    // Right band
    // ------------------------------------------------------------
    
    const auto& right = state.bands[2];
    
    setFloat(
             "RightFrequency",
             right.frequency);
    
    setFloat(
             "RightGain",
             right.gain);
    
    setFloat(
             "RightQ",
             right.q);
    
    setChoice(
              "RightType",
              right.type == EQBandType::highShelf ? 0 : 1);
}

//==============================================================================
bool JuggernautAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* JuggernautAudioProcessor::createEditor()
{
    return new JuggernautAudioProcessorEditor(*this);
}

//==============================================================================
void JuggernautAudioProcessor::getStateInformation(
                                                   juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary(*xml, destData);
}

void JuggernautAudioProcessor::setStateInformation(
                                                   const void* data,
                                                   int sizeInBytes)
{
    auto xml = getXmlFromBinary(data, sizeInBytes);
    
    if (xml == nullptr)
        return;
    
    const auto state = juce::ValueTree::fromXml(*xml);
    
    if (!state.isValid())
        return;
    
    if (state.getType() == apvts.state.getType())
    {
        apvts.replaceState(state);
        parametersChanged.store(true, std::memory_order_release);
        sendChangeMessage();
    }
}

void JuggernautAudioProcessor::reset()
{
    for (auto& eq : parametricEQ1_)
        eq.reset();
    
    for (auto& eq : parametricEQ2_)
        eq.reset();
    
    for (auto& eq : parametricEQ3_)
        eq.reset();
    
    parametersChanged.store(true, std::memory_order_release);
}

}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Juggernaut::JuggernautAudioProcessor();
}
