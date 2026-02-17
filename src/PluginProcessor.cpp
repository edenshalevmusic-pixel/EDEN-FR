#include "PluginProcessor.h"
#include "PluginEditor.h"

EdenFRProcessor::EdenFRProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
}

EdenFRProcessor::~EdenFRProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout EdenFRProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("drive", 1), "Drive",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.3f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("mix", 1), "Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.5f));

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID("gear", 1), "Gear", 1, 9, 1));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("output", 1), "Output",
        juce::NormalisableRange<float>(-24.0f, 6.0f, 0.1f), 0.0f));

    return { params.begin(), params.end() };
}

void EdenFRProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    // 2x oversampling for cleaner distortion harmonics
    oversampling = std::make_unique<juce::dsp::Oversampling<float>>(
        2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
    oversampling->initProcessing(static_cast<size_t>(samplesPerBlock));

    // DC blocker: high-pass at 5 Hz
    auto dcCoeffs = juce::dsp::IIR::Coefficients<float>::makeHighPass(sampleRate, 5.0f);
    dcBlockerL.coefficients = dcCoeffs;
    dcBlockerR.coefficients = dcCoeffs;
    dcBlockerL.reset();
    dcBlockerR.reset();

    // Pre-filter: gentle low-pass to tame harsh input
    auto preCoeffs = juce::dsp::IIR::Coefficients<float>::makeLowPass(sampleRate * 2.0, 16000.0);
    preFilterL.coefficients = preCoeffs;
    preFilterR.coefficients = preCoeffs;
    preFilterL.reset();
    preFilterR.reset();

    // Post-filter: low-pass to smooth output
    auto postCoeffs = juce::dsp::IIR::Coefficients<float>::makeLowPass(sampleRate, 18000.0);
    postFilterL.coefficients = postCoeffs;
    postFilterR.coefficients = postCoeffs;
    postFilterL.reset();
    postFilterR.reset();

    // Prepare FX processors (gears 7-9)
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = 2;

    // Gear 7: Flanger (using Chorus with flanger-style settings)
    flanger.prepare(spec);
    flanger.reset();

    // Gear 8: Phaser
    phaser.prepare(spec);
    phaser.reset();

    // Gear 9: Reverb
    reverb.prepare(spec);
    reverb.reset();
}

void EdenFRProcessor::releaseResources()
{
    oversampling.reset();
}

bool EdenFRProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    if (layouts.getMainInputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return true;
}

//=============================================================================
// DISTORTION ALGORITHMS
//=============================================================================

float EdenFRProcessor::processSoftClip(float x, float drive)
{
    // Gear 1: Warm tanh soft clipping
    float gain = 1.0f + drive * 20.0f;
    return std::tanh(x * gain) / std::tanh(gain);
}

float EdenFRProcessor::processHardClip(float x, float drive)
{
    // Gear 2: Classic hard clipping
    float gain = 1.0f + drive * 30.0f;
    float clipped = juce::jlimit(-1.0f, 1.0f, x * gain);
    return clipped;
}

float EdenFRProcessor::processTubeEmulation(float x, float drive)
{
    // Gear 3: Asymmetric tube-style clipping
    float gain = 1.0f + drive * 15.0f;
    float input = x * gain;

    if (input >= 0.0f)
    {
        // Positive: soft saturation
        return 1.0f - std::exp(-input);
    }
    else
    {
        // Negative: harder clipping (asymmetric)
        float k = 1.0f + drive * 5.0f;
        return -std::tanh(-input * k) / std::tanh(k);
    }
}

float EdenFRProcessor::processFuzz(float x, float drive)
{
    // Gear 4: Aggressive fuzz with squared waveshaping
    float gain = 1.0f + drive * 40.0f;
    float input = x * gain;
    float sign = (input >= 0.0f) ? 1.0f : -1.0f;
    float absInput = std::abs(input);
    float shaped = 1.0f - std::pow(1.0f - juce::jmin(absInput, 1.0f), 2.0f + drive * 8.0f);
    return sign * shaped;
}

float EdenFRProcessor::processBitcrusher(float x, float drive)
{
    // Gear 5: Bitcrusher - reduce bit depth
    float gain = 1.0f + drive * 5.0f;
    float input = x * gain;
    float bits = 16.0f - drive * 12.0f; // 16-bit down to 4-bit
    float levels = std::pow(2.0f, bits);
    float crushed = std::round(input * levels) / levels;
    return juce::jlimit(-1.0f, 1.0f, crushed);
}

float EdenFRProcessor::processRectifier(float x, float drive)
{
    // Gear 6: Full-wave rectification (high-gain metal)
    float gain = 1.0f + drive * 25.0f;
    float input = x * gain;
    float rectified = std::abs(input);
    // Apply soft clipping on the rectified signal
    return std::tanh(rectified * (1.0f + drive * 3.0f)) * 0.8f;
}

//=============================================================================
// MAIN PROCESS
//=============================================================================

void EdenFRProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    int totalNumInputChannels = getTotalNumInputChannels();
    int totalNumOutputChannels = getTotalNumOutputChannels();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    // Get parameter values (thread-safe)
    float drive = apvts.getRawParameterValue("drive")->load();
    float mix = apvts.getRawParameterValue("mix")->load();
    int gear = static_cast<int>(apvts.getRawParameterValue("gear")->load());
    float outputGain = juce::Decibels::decibelsToGain(
        apvts.getRawParameterValue("output")->load());

    // Store dry signal
    juce::AudioBuffer<float> dryBuffer;
    dryBuffer.makeCopyOf(buffer);

    // Gears 1-6: Per-sample distortion with oversampling
    if (gear >= 1 && gear <= 6)
    {
        // Upsample
        juce::dsp::AudioBlock<float> block(buffer);
        auto oversampledBlock = oversampling->processSamplesUp(block);
        int numOversampledSamples = static_cast<int>(oversampledBlock.getNumSamples());

        // Process distortion on oversampled signal
        for (int ch = 0; ch < 2 && ch < static_cast<int>(oversampledBlock.getNumChannels()); ++ch)
        {
            float* channelData = oversampledBlock.getChannelPointer(static_cast<size_t>(ch));
            auto& preFilter = (ch == 0) ? preFilterL : preFilterR;

            for (int i = 0; i < numOversampledSamples; ++i)
            {
                float sample = preFilter.processSample(channelData[i]);

                switch (gear)
                {
                    case 1: sample = processSoftClip(sample, drive); break;
                    case 2: sample = processHardClip(sample, drive); break;
                    case 3: sample = processTubeEmulation(sample, drive); break;
                    case 4: sample = processFuzz(sample, drive); break;
                    case 5: sample = processBitcrusher(sample, drive); break;
                    case 6: sample = processRectifier(sample, drive); break;
                    default: break;
                }

                channelData[i] = sample;
            }
        }

        // Downsample back
        oversampling->processSamplesDown(block);
    }
    // Gears 7-9: Block-level FX processing (Flanger, Phaser, Reverb)
    else if (gear >= 7 && gear <= 9)
    {
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> context(block);

        if (gear == 7)
        {
            // Flanger: drive controls depth & rate
            flanger.setCentreDelay(1.5f);
            flanger.setDepth(0.15f + drive * 0.75f);        // 0.15 - 0.9
            flanger.setRate(0.2f + drive * 4.8f);           // 0.2 - 5.0 Hz
            flanger.setFeedback(drive * 0.85f - 0.1f);      // -0.1 - 0.75
            flanger.setMix(0.5f + drive * 0.4f);            // 0.5 - 0.9
            flanger.process(context);
        }
        else if (gear == 8)
        {
            // Phaser: drive controls depth & rate
            phaser.setCentreFrequency(800.0f + drive * 1200.0f); // 800 - 2000 Hz
            phaser.setDepth(0.2f + drive * 0.7f);               // 0.2 - 0.9
            phaser.setRate(0.2f + drive * 3.8f);                // 0.2 - 4.0 Hz
            phaser.setFeedback(drive * 0.7f);                   // 0 - 0.7
            phaser.setMix(0.5f + drive * 0.4f);                // 0.5 - 0.9
            phaser.process(context);
        }
        else // gear == 9
        {
            // Reverb: drive controls room size & damping
            reverbParams.roomSize = 0.2f + drive * 0.75f;    // 0.2 - 0.95
            reverbParams.damping = 0.3f + drive * 0.5f;      // 0.3 - 0.8
            reverbParams.wetLevel = 0.3f + drive * 0.6f;     // 0.3 - 0.9
            reverbParams.dryLevel = 1.0f - drive * 0.5f;     // 1.0 - 0.5
            reverbParams.width = 0.5f + drive * 0.5f;        // 0.5 - 1.0
            reverb.setParameters(reverbParams);
            reverb.process(context);
        }
    }

    // Post-processing: DC blocker + post filter + mix + output gain
    int numSamples = buffer.getNumSamples();
    for (int ch = 0; ch < 2 && ch < buffer.getNumChannels(); ++ch)
    {
        float* wet = buffer.getWritePointer(ch);
        const float* dry = dryBuffer.getReadPointer(ch);
        auto& dcBlocker = (ch == 0) ? dcBlockerL : dcBlockerR;
        auto& postFilter = (ch == 0) ? postFilterL : postFilterR;

        for (int i = 0; i < numSamples; ++i)
        {
            // Post filter
            float filtered = postFilter.processSample(wet[i]);
            // DC blocking
            filtered = dcBlocker.processSample(filtered);
            // Dry/wet mix
            wet[i] = (dry[i] * (1.0f - mix) + filtered * mix) * outputGain;
        }
    }

    // Calculate RMS for visual feedback
    float rms = buffer.getRMSLevel(0, 0, numSamples);
    currentRMS.store(rms);
}

//=============================================================================
// STATE
//=============================================================================

void EdenFRProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void EdenFRProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

//=============================================================================
// EDITOR & FACTORY
//=============================================================================

juce::AudioProcessorEditor* EdenFRProcessor::createEditor()
{
    return new EdenFREditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EdenFRProcessor();
}
