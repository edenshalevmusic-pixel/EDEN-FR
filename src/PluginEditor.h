#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PhotoWheelKnob.h"
#include "GearboxPanel.h"
#include "SpeedEffect.h"
#include "BackfireEffect.h"
#include "IntroAnimation.h"
#include "CarImageData.h"
#include "WheelFrontData.h"
#include "WheelRearData.h"

class EdenFREditor : public juce::AudioProcessorEditor, public juce::Timer
{
public:
    EdenFREditor(EdenFRProcessor&);
    ~EdenFREditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void timerCallback() override;

private:
    EdenFRProcessor& processorRef;

    // Components - photo-based wheel knobs
    PhotoWheelKnob driveWheel { "DRIVE" };
    PhotoWheelKnob mixWheel { "DRY/WET" };
    GearboxPanel gearboxPanel;
    SpeedEffect speedEffect;
    BackfireEffect backfireEffect;
    IntroAnimation introAnimation;

    // Car body image (wheels removed/inpainted)
    juce::Image carBodyImage;
    void drawCar(juce::Graphics& g, juce::Rectangle<float> area);
    void drawWindshieldClickArea(juce::Graphics& g, juce::Rectangle<float> area);
    void drawStatusBar(juce::Graphics& g, juce::Rectangle<float> area);

    // Window click zone
    juce::Rectangle<float> windowClickZone;

    // Parameter attachment for gear
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gearAttachment;
    juce::Slider hiddenGearSlider;

    // Current drive value for visual feedback
    float currentDrive = 0.0f;
    float smoothedDrive = 0.0f;

    // Wheel position constants (relative to car body image)
    static constexpr float frontWheelRelX = 0.1615f;
    static constexpr float frontWheelRelY = 0.7450f;
    static constexpr float frontWheelRelR = 0.0769f;
    static constexpr float rearWheelRelX = 0.8308f;
    static constexpr float rearWheelRelY = 0.7248f;
    static constexpr float rearWheelRelR = 0.0692f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EdenFREditor)
};
