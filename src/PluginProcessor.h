#pragma once
#include <JuceHeader.h>

class EdenFRProcessor : public juce::AudioProcessor
{
public:
    EdenFRProcessor();
    ~EdenFRProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }

    // Current RMS level for visual feedback
    float getCurrentRMSLevel() const { return currentRMS.load(); }

private:
    juce::AudioProcessorValueTreeState apvts;
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Oversampling for cleaner distortion
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;

    // DC blocker filter
    juce::dsp::IIR::Filter<float> dcBlockerL, dcBlockerR;

    // Pre/post filtering
    juce::dsp::IIR::Filter<float> preFilterL, preFilterR;
    juce::dsp::IIR::Filter<float> postFilterL, postFilterR;

    // FX processors (gears 7-9)
    juce::dsp::Chorus<float> flanger;
    juce::dsp::Phaser<float> phaser;
    juce::dsp::Reverb reverb;
    juce::dsp::Reverb::Parameters reverbParams;

    std::atomic<float> currentRMS { 0.0f };
    double currentSampleRate = 44100.0;

    // Distortion processing per-sample
    float processSoftClip(float x, float drive);
    float processHardClip(float x, float drive);
    float processTubeEmulation(float x, float drive);
    float processFuzz(float x, float drive);
    float processBitcrusher(float x, float drive);
    float processRectifier(float x, float drive);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EdenFRProcessor)
};
