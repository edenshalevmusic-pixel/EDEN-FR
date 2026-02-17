#pragma once
#include <JuceHeader.h>

class IntroAnimation : public juce::Component, public juce::Timer
{
public:
    IntroAnimation();
    ~IntroAnimation() override;

    void paint(juce::Graphics& g) override;
    void timerCallback() override;

    void start();
    bool isFinished() const { return finished; }
    void setOnFinished(std::function<void()> cb) { onFinished = std::move(cb); }

private:
    enum class Phase
    {
        FadeIn,        // Fade in from black showing front view
        RotateToSide,  // Animate rotation from front to side
        SettleIn,      // Final settle on side profile
        FadeOut,       // Fade out intro overlay
        Done
    };

    void drawCarFront(juce::Graphics& g, juce::Rectangle<float> area, float alpha);
    void drawCarThreeQuarter(juce::Graphics& g, juce::Rectangle<float> area, float alpha);
    void drawCarSide(juce::Graphics& g, juce::Rectangle<float> area, float alpha);
    void drawCarBody(juce::Graphics& g, float x, float y, float w, float h,
                     float perspective); // 0=front, 0.5=3/4, 1=side

    Phase currentPhase = Phase::FadeIn;
    float phaseProgress = 0.0f;
    float totalProgress = 0.0f; // 0 to 1 over entire animation
    bool finished = false;
    bool started = false;
    float blackAlpha = 1.0f;

    std::function<void()> onFinished;

    // EDEN FR text animation
    float textGlow = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(IntroAnimation)
};
