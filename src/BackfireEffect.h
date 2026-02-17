#pragma once
#include <JuceHeader.h>

class BackfireEffect : public juce::Component, public juce::Timer
{
public:
    BackfireEffect();
    ~BackfireEffect() override;

    void paint(juce::Graphics& g) override;
    void timerCallback() override;

    void setExhaustPosition(float x, float y);
    void setDriveAmount(float drive);

private:
    struct FlameParticle
    {
        float x, y;
        float vx, vy;
        float size;
        float life;     // 1.0 = just born, 0.0 = dead
        float decay;
        juce::Colour colour;
    };

    float exhaustX = 0.0f;
    float exhaustY = 0.0f;
    float driveAmount = 0.0f;
    float timeSinceLastFire = 0.0f;
    float nextFireInterval = 2.0f;
    bool isFiring = false;
    int fireFramesLeft = 0;

    std::vector<FlameParticle> particles;
    juce::Random rng;

    void triggerBackfire();
    void spawnFlameParticle();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BackfireEffect)
};
