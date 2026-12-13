#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>

#include "AmpEngine.h"
#include "Parameters.h"

class DeepAmpAudioProcessor : public juce::AudioProcessor
{
public:
    DeepAmpAudioProcessor();
    ~DeepAmpAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    // Hinweis: Die Werkspresets werden bewusst NICHT als Host-Programme angeboten
    // (manche Hosts rufen setCurrentProgram beim Laden auf und wuerden sonst den
    // gespeicherten Zustand ueberschreiben). Sie sind ueber die Oberflaeche waehlbar.
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Presets
    int  getNumPresets() const;
    juce::String getPresetName (int index) const;
    void applyPreset (int index);

    // Cabinet-Impulsantwort
    bool loadIR (const juce::File&);
    void clearIR();
    juce::String getIRName() const;

    // Fuer Tests / Anzeige
    int getOversamplingLatency() const { return latencyReported; }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    deepamp::AmpParams readAmpParams() const;
    void updateCab();

    static constexpr int osStages = 2;   // 2 Stufen = 4-faches Oversampling

    struct Raw
    {
        std::atomic<float>* f[deepamp::kNumFloatParams] {};
        std::atomic<float>* channel = nullptr;
        std::atomic<float>* boost   = nullptr;
        std::atomic<float>* gateOn  = nullptr;
        std::atomic<float>* cabOn   = nullptr;
    } raw;

    float rawValue (const char* id) const;

    deepamp::AmpEngine engine;
    deepamp::NoiseGate gate;
    juce::dsp::Oversampling<float> oversampling { 1, osStages,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false };

    // eingebaute Boxensimulation
    deepamp::Biquad cabHp, cabRes, cabPresence, cabLp1, cabLp2;

    juce::dsp::Convolution convolution;
    juce::AudioFormatManager formatManager;
    std::atomic<bool> irLoaded { false };
    juce::String irName;

    juce::AudioBuffer<float> monoBuffer;
    juce::SmoothedValue<float> inGain, outGain;
    int maxBlock = 512;
    int latencyReported = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DeepAmpAudioProcessor)
};
