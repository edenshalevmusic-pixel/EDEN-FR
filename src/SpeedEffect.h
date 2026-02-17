#pragma once
#include <JuceHeader.h>

class SpeedEffect : public juce::Component, public juce::Timer
{
public:
    SpeedEffect();
    ~SpeedEffect() override;

    void paint(juce::Graphics& g) override;
    void timerCallback() override;

    void setDriveAmount(float drive); // 0.0 - 1.0
    void setEnabled(bool enabled);

private:
    struct SpeedLine
    {
        float x, y;
        float length;
        float speed;
        float alpha;
        float thickness;
    };

    std::vector<SpeedLine> lines;
    float driveAmount = 0.0f;
    float shakeOffsetX = 0.0f;
    float shakeOffsetY = 0.0f;
    bool effectEnabled = true;
    juce::Random rng;

    void spawnLine();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpeedEffect)
};
