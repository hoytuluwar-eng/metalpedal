#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace deepamp;

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout DeepAmpAudioProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ids::channel, 1 }, "Channel", juce::StringArray { "Clean", "Lead" }, 1));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ids::boost,  1 }, "Boost",     false));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ids::gateOn, 1 }, "Noise Gate", true));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ids::cabOn,  1 }, "Cabinet",    true));

    for (const auto& p : kFloatParams)
    {
        const float interval = p.decimals == 0 ? 1.0f : 0.1f;
        const char* unit = p.unit;
        const int dec = p.decimals;

        auto attrs = juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([unit, dec] (float v, int)
            {
                juce::String u (unit);
                if (u == "Hz" && v >= 1000.0f)
                    return juce::String (v / 1000.0f, 1) + " kHz";
                return juce::String (v, dec) + (u.isEmpty() ? juce::String() : " " + u);
            })
            .withValueFromStringFunction ([] (const juce::String& t)
            {
                const float v = t.getFloatValue();
                return t.containsIgnoreCase ("k") ? v * 1000.0f : v;
            });

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { p.id, 1 }, p.name,
            juce::NormalisableRange<float> (p.min, p.max, interval, p.skew), p.def, attrs));
    }

    return layout;
}

//==============================================================================
DeepAmpAudioProcessor::DeepAmpAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    formatManager.registerBasicFormats();

    for (int i = 0; i < kNumFloatParams; ++i)
        raw.f[i] = apvts.getRawParameterValue (kFloatParams[i].id);

    raw.channel = apvts.getRawParameterValue (ids::channel);
    raw.boost   = apvts.getRawParameterValue (ids::boost);
    raw.gateOn  = apvts.getRawParameterValue (ids::gateOn);
    raw.cabOn   = apvts.getRawParameterValue (ids::cabOn);
}

float DeepAmpAudioProcessor::rawValue (const char* id) const
{
    for (int i = 0; i < kNumFloatParams; ++i)
        if (std::strcmp (kFloatParams[i].id, id) == 0)
            return raw.f[i]->load();

    jassertfalse;
    return 0.0f;
}

AmpParams DeepAmpAudioProcessor::readAmpParams() const
{
    AmpParams p;
    p.lead       = raw.channel->load() > 0.5f;
    p.boost      = raw.boost->load() > 0.5f;
    p.gain       = rawValue ("gain");
    p.bass       = rawValue ("bass");
    p.mid        = rawValue ("mid");
    p.treble     = rawValue ("treble");
    p.presence   = rawValue ("presence");
    p.tightHz    = rawValue ("tight");
    p.bias       = rawValue ("bias");
    p.hardness   = rawValue ("hardness");
    p.fizzHz     = rawValue ("fizz");
    p.interLowHz = rawValue ("interLow");
    p.bassHz     = rawValue ("bassFreq");
    p.midHz      = rawValue ("midFreq");
    p.trebleHz   = rawValue ("trebleFreq");
    p.presHz     = rawValue ("presFreq");
    p.powerDrive = rawValue ("powerDrive");
    return p;
}

//==============================================================================
bool DeepAmpAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();

    const bool inOk  = in  == juce::AudioChannelSet::mono() || in  == juce::AudioChannelSet::stereo();
    const bool outOk = out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
    return inOk && outOk;
}

void DeepAmpAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    maxBlock = std::max (samplesPerBlock, 64);
    monoBuffer.setSize (1, maxBlock, false, true, false);

    oversampling.initProcessing ((size_t) maxBlock);
    oversampling.reset();
    latencyReported = (int) std::lround (oversampling.getLatencyInSamples());
    setLatencySamples (latencyReported);

    engine.prepare (sampleRate * (double) (1 << osStages));
    gate.prepare (sampleRate);

    for (auto* f : { &cabHp, &cabRes, &cabPresence, &cabLp1, &cabLp2 })
        f->prepare (sampleRate);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlock, 1 };
    convolution.prepare (spec);
    convolution.reset();

    inGain.reset (sampleRate, 0.02);
    outGain.reset (sampleRate, 0.02);
    inGain.setCurrentAndTargetValue  (juce::Decibels::decibelsToGain (rawValue ("inputGain")));
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (rawValue ("output")));
}

void DeepAmpAudioProcessor::updateCab()
{
    using T = Biquad::Type;
    cabHp.set       (T::highPass, rawValue ("cabLow"), 0.7071);
    cabRes.set      (T::peak, 110.0, 1.0, 3.0);
    cabPresence.set (T::peak, 3200.0, 1.5, 1.5);
    cabLp1.set      (T::lowPass, rawValue ("cabTop"), 0.5412);   // 4. Ordnung (Butterworth)
    cabLp2.set      (T::lowPass, rawValue ("cabTop"), 1.3066);
}

void DeepAmpAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn      = getTotalNumInputChannels();
    const int numOut     = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    // Parameter einmal pro Block lesen
    engine.setParams (readAmpParams());
    gate.setParams (raw.gateOn->load() > 0.5f, rawValue ("gateThresh"), rawValue ("gateRelease"));
    updateCab();
    inGain.setTargetValue  (juce::Decibels::decibelsToGain (rawValue ("inputGain")));
    outGain.setTargetValue (juce::Decibels::decibelsToGain (rawValue ("output")));

    const bool cabEnabled = raw.cabOn->load() > 0.5f;
    const bool useIR      = irLoaded.load();

    int pos = 0;
    while (pos < numSamples)
    {
        const int n = std::min (maxBlock, numSamples - pos);
        float* mono = monoBuffer.getWritePointer (0);

        // 1) Eingang: auf Mono mischen, Input-Gain, Noise Gate
        for (int i = 0; i < n; ++i)
        {
            float s = 0.0f;
            for (int ch = 0; ch < numIn; ++ch)
                s += buffer.getReadPointer (ch)[pos + i];
            if (numIn > 1) s /= (float) numIn;

            mono[i] = gate.process (s * inGain.getNextValue());
        }

        // 2) Verstaerker im 4x-Oversampling
        juce::dsp::AudioBlock<float> block (monoBuffer.getArrayOfWritePointers(), 1, (size_t) n);
        auto up = oversampling.processSamplesUp (block);
        float* d = up.getChannelPointer (0);
        for (size_t i = 0; i < up.getNumSamples(); ++i)
            d[i] = (float) engine.process ((double) d[i]);
        oversampling.processSamplesDown (block);

        // 3) Box
        if (cabEnabled)
        {
            if (useIR)
            {
                juce::dsp::ProcessContextReplacing<float> ctx (block);
                convolution.process (ctx);
            }
            else
            {
                for (int i = 0; i < n; ++i)
                {
                    double v = cabHp.process ((double) mono[i]);
                    v = cabRes.process (v);
                    v = cabPresence.process (v);
                    v = cabLp2.process (cabLp1.process (v));
                    mono[i] = (float) v;
                }
            }
        }

        // 4) Ausgang (Mono -> alle Ausgangskanaele)
        for (int i = 0; i < n; ++i)
        {
            const float s = mono[i] * outGain.getNextValue();
            for (int ch = 0; ch < numOut; ++ch)
                buffer.getWritePointer (ch)[pos + i] = s;
        }

        pos += n;
    }
}

//==============================================================================
int DeepAmpAudioProcessor::getNumPresets() const { return (int) getPresets().size(); }

juce::String DeepAmpAudioProcessor::getPresetName (int index) const
{
    const auto& p = getPresets();
    return juce::isPositiveAndBelow (index, (int) p.size()) ? juce::String (p[(size_t) index].name) : juce::String();
}

void DeepAmpAudioProcessor::applyPreset (int index)
{
    const auto& presets = getPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;

    // erst alles auf Standard ...
    for (auto* param : getParameters())
        param->setValueNotifyingHost (param->getDefaultValue());

    // ... dann die Werte des Presets
    for (const auto& v : presets[(size_t) index].values)
        if (auto* param = apvts.getParameter (v.id))
            param->setValueNotifyingHost (param->convertTo0to1 (v.value));

    apvts.state.setProperty ("preset", index, nullptr);
}

//==============================================================================
bool DeepAmpAudioProcessor::loadIR (const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr)
        return false;

    convolution.loadImpulseResponse (file,
                                     juce::dsp::Convolution::Stereo::no,
                                     juce::dsp::Convolution::Trim::yes,
                                     65536,
                                     juce::dsp::Convolution::Normalise::yes);
    irName = file.getFileName();
    irLoaded = true;
    apvts.state.setProperty ("irPath", file.getFullPathName(), nullptr);
    return true;
}

void DeepAmpAudioProcessor::clearIR()
{
    irLoaded = false;
    irName = {};
    apvts.state.setProperty ("irPath", "", nullptr);
}

juce::String DeepAmpAudioProcessor::getIRName() const { return irName; }

//==============================================================================
void DeepAmpAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void DeepAmpAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));

            const auto path = apvts.state.getProperty ("irPath").toString();
            if (path.isNotEmpty() && ! loadIR (juce::File (path)))
                clearIR();
            else if (path.isEmpty())
                clearIR();
        }
    }
}

juce::AudioProcessorEditor* DeepAmpAudioProcessor::createEditor()
{
    return new DeepAmpAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DeepAmpAudioProcessor();
}
